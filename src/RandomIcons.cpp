// Íconos aleatorios por canje de puntos de canal.
//
// Cómo llega el canje: un programa externo (por ejemplo Streamer.bot) agrega una línea
// al archivo "canjes.txt" en la carpeta del mod cada vez que alguien canjea la recompensa.
// La línea puede ser el nombre de quien canjeó. El mod lee el archivo, lo vacía y pone
// cada canje en una cola. En cada intento nuevo se usa un canje de la cola.

#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/loader/ModEvent.hpp>
#include <Geode/ui/Notification.hpp>

#include <array>
#include <charconv>
#include <deque>
#include <random>
#include <string>
#include <vector>

#include "Shared.hpp"

using namespace geode::prelude;

namespace {

constexpr int kColorCount = 107;   // colores 0..106 de GD 2.2
constexpr size_t kMaxQueue = 50;

std::deque<std::string> g_queue;
long long g_lastPoll = 0;
bool g_randomizedThisLevel = false;

std::mt19937& rng() {
    static std::mt19937 r{std::random_device{}()};
    return r;
}

int randInt(int lo, int hi) {
    std::uniform_int_distribution<int> d(lo, hi);
    return d(rng());
}

std::string trim(std::string_view s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string_view::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return std::string(s.substr(a, b - a + 1));
}

void updatePending() {
    contador::g_randomPending = static_cast<int>(g_queue.size());
}

// Lee canjes.txt, lo vacía y mete cada línea en la cola.
void pollTrigger() {
    g_lastPoll = contador::nowMs();
    if (!Mod::get()->getSettingValue<bool>("random-enabled")) return;

    auto path = Mod::get()->getSaveDir() / "canjes.txt";
    auto content = file::readString(path).unwrapOr(std::string());
    if (trim(content).empty()) return;
    log::info("canjes.txt: {} bytes leídos", content.size());

    if (file::writeString(path, "").isErr()) {
        log::warn("No se pudo vaciar canjes.txt");
    }

    std::vector<std::string> nuevos;
    size_t start = 0;
    while (start <= content.size()) {
        size_t end = content.find('\n', start);
        if (end == std::string::npos) end = content.size();
        auto line = trim(std::string_view(content).substr(start, end - start));
        if (!line.empty()) nuevos.push_back(line.size() > 40 ? line.substr(0, 40) : line);
        start = end + 1;
    }

    for (auto& n : nuevos) {
        if (g_queue.size() < kMaxQueue) g_queue.push_back(n);
    }
    updatePending();
    contador::writeOutput();

    if (!nuevos.empty() && Mod::get()->getSettingValue<bool>("random-notify")) {
        Notification::create(
            fmt::format("{} canjeó íconos aleatorios (siguiente intento)", nuevos.back()),
            NotificationIcon::Info, 2.f
        )->show();
    }
}

int pickIcon(IconType type, bool onlyUnlocked) {
    auto gm = GameManager::sharedState();
    int count = gm->countForType(type);
    if (count < 1) return 1;
    if (!onlyUnlocked) return randInt(1, count);

    std::vector<int> ids;
    for (int i = 1; i <= count; i++) {
        if (gm->isIconUnlocked(i, type)) ids.push_back(i);
    }
    if (ids.empty()) return 1;
    return ids[randInt(0, static_cast<int>(ids.size()) - 1)];
}

int pickColor(UnlockType type, bool onlyUnlocked) {
    if (!onlyUnlocked) return randInt(0, kColorCount - 1);
    auto gm = GameManager::sharedState();
    std::vector<int> ids;
    for (int i = 0; i < kColorCount; i++) {
        if (gm->isColorUnlocked(i, type)) ids.push_back(i);
    }
    if (ids.empty()) return 0;
    return ids[randInt(0, static_cast<int>(ids.size()) - 1)];
}

// --- Respaldo de tus íconos originales ---------------------------------------

std::array<int, 12> currentKit() {
    auto gm = GameManager::sharedState();
    return {
        gm->m_playerFrame.value(), gm->m_playerShip.value(), gm->m_playerBall.value(),
        gm->m_playerBird.value(), gm->m_playerDart.value(), gm->m_playerRobot.value(),
        gm->m_playerSpider.value(), gm->m_playerSwing.value(), gm->m_playerJetpack.value(),
        gm->m_playerColor.value(), gm->m_playerColor2.value(), gm->m_playerGlowColor.value()
    };
}

void applyKit(std::array<int, 12> const& k) {
    auto gm = GameManager::sharedState();
    gm->setPlayerFrame(k[0]);
    gm->setPlayerShip(k[1]);
    gm->setPlayerBall(k[2]);
    gm->setPlayerBird(k[3]);
    gm->setPlayerDart(k[4]);
    gm->setPlayerRobot(k[5]);
    gm->setPlayerSpider(k[6]);
    gm->setPlayerSwing(k[7]);
    gm->setPlayerJetpack(k[8]);
    gm->setPlayerColor(k[9]);
    gm->setPlayerColor2(k[10]);
    gm->m_playerGlowColor = k[11];
}

void backupIfNeeded() {
    if (!Mod::get()->getSavedValue<std::string>("icon-backup", "").empty()) return;
    auto k = currentKit();
    std::string s;
    for (size_t i = 0; i < k.size(); i++) {
        if (i) s += ',';
        s += std::to_string(k[i]);
    }
    Mod::get()->setSavedValue<std::string>("icon-backup", s);
}

bool restoreBackup() {
    auto s = Mod::get()->getSavedValue<std::string>("icon-backup", "");
    if (s.empty()) return false;

    std::array<int, 12> k{};
    size_t idx = 0;
    char const* p = s.data();
    char const* end = s.data() + s.size();
    while (p < end && idx < k.size()) {
        auto [next, ec] = std::from_chars(p, end, k[idx]);
        if (ec != std::errc()) return false;
        idx++;
        p = (next < end && *next == ',') ? next + 1 : next;
    }
    if (idx != k.size()) return false;

    applyKit(k);
    Mod::get()->setSavedValue<std::string>("icon-backup", std::string());
    return true;
}

void randomizeKit() {
    backupIfNeeded();
    bool u = Mod::get()->getSettingValue<bool>("only-unlocked");
    applyKit({
        pickIcon(IconType::Cube, u), pickIcon(IconType::Ship, u), pickIcon(IconType::Ball, u),
        pickIcon(IconType::Ufo, u), pickIcon(IconType::Wave, u), pickIcon(IconType::Robot, u),
        pickIcon(IconType::Spider, u), pickIcon(IconType::Swing, u), pickIcon(IconType::Jetpack, u),
        pickColor(UnlockType::Col1, u), pickColor(UnlockType::Col2, u), pickColor(UnlockType::Col2, u)
    });
}

// Aplica los íconos del GameManager al jugador que ya está en pantalla.
void applyToPlayer(PlayerObject* p) {
    if (!p) return;
    auto gm = GameManager::sharedState();

    p->setColor(gm->colorForIdx(gm->m_playerColor.value()));
    p->setSecondColor(gm->colorForIdx(gm->m_playerColor2.value()));
    if (gm->m_playerGlow) {
        p->m_glowColor = gm->colorForIdx(gm->m_playerGlowColor.value());
        p->updateGlowColor();
    }

    int cube = gm->m_playerFrame.value();
    if (p->m_isShip) {
        if (p->m_isPlatformer) p->updatePlayerJetpackFrame(gm->m_playerJetpack.value());
        else p->updatePlayerShipFrame(gm->m_playerShip.value());
        p->updatePlayerFrame(cube); // el cubo que va dentro de la nave
    }
    else if (p->m_isBall) p->updatePlayerRollFrame(gm->m_playerBall.value());
    else if (p->m_isBird) {
        p->updatePlayerBirdFrame(gm->m_playerBird.value());
        p->updatePlayerFrame(cube);
    }
    else if (p->m_isDart) p->updatePlayerDartFrame(gm->m_playerDart.value());
    else if (p->m_isRobot) p->updatePlayerRobotFrame(gm->m_playerRobot.value());
    else if (p->m_isSpider) p->updatePlayerSpiderFrame(gm->m_playerSpider.value());
    else if (p->m_isSwing) p->updatePlayerSwingFrame(gm->m_playerSwing.value());
    else p->updatePlayerFrame(cube);
}

void restoreNow(bool notify) {
    if (!restoreBackup()) {
        if (notify) Notification::create("No hay íconos que restaurar", NotificationIcon::Info, 1.f)->show();
        return;
    }
    if (auto pl = PlayLayer::get()) {
        applyToPlayer(pl->m_player1);
        applyToPlayer(pl->m_player2);
    }
    if (notify) Notification::create("Íconos restaurados", NotificationIcon::Success, 1.f)->show();
}

} // namespace

// --- Llamadas desde el hook de PlayLayer en main.cpp -------------------------

namespace {
    bool g_pendingApply = false;
    std::string g_pendingBy;
}

void random_icons::beforeReset() {
    pollTrigger();
    g_pendingApply = false;
    if (!Mod::get()->getSettingValue<bool>("random-enabled") || g_queue.empty()) return;

    g_pendingBy = g_queue.front();
    g_queue.pop_front();
    updatePending();
    randomizeKit(); // antes del reset, para que el nivel arranque con el nuevo kit
    g_pendingApply = true;
    log::info("Íconos aleatorios sorteados (canje de {})", g_pendingBy);
}

void random_icons::afterReset(PlayLayer* layer) {
    if (!g_pendingApply || !layer) return;
    g_pendingApply = false;
    g_randomizedThisLevel = true;

    applyToPlayer(layer->m_player1);
    applyToPlayer(layer->m_player2);

    contador::g_randomBy = g_pendingBy;
    contador::g_randomAt = contador::nowMs();
    contador::writeOutput();
    log::info("Íconos aleatorios aplicados al jugador");
    if (Mod::get()->getSettingValue<bool>("random-notify")) {
        Notification::create(fmt::format("Íconos aleatorios por {}", g_pendingBy), NotificationIcon::Success, 1.5f)->show();
    }
}

void random_icons::onUpdate() {
    if (contador::nowMs() - g_lastPoll >= 500) pollTrigger();
}

void random_icons::onQuit() {
    if (g_randomizedThisLevel && Mod::get()->getSettingValue<bool>("restore-on-exit")) {
        restoreBackup();
    }
    g_randomizedThisLevel = false;
}

// La primera vez que aparece el menú principal (ya con tu partida cargada):
// si el juego se cerró a medio nivel con íconos aleatorios, regresa tus íconos.
class $modify(RandomIconsMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        static bool checked = false;
        if (!checked) {
            checked = true;
            if (Mod::get()->getSettingValue<bool>("restore-on-exit")) restoreBackup();
        }
        return true;
    }
};

$on_mod(Loaded) {
    // Descarta canjes viejos que hayan llegado con el juego cerrado.
    auto path = Mod::get()->getSaveDir() / "canjes.txt";
    if (file::writeString(path, "").isErr()) {
        log::warn("No se pudo crear canjes.txt");
    }

    ButtonSettingPressedEventV3(Mod::get(), "random-buttons").listen([](auto buttonKey) {
        if (buttonKey == "test") {
            g_queue.push_back("Prueba");
            updatePending();
            contador::writeOutput();
            Notification::create("Íconos aleatorios en el siguiente intento", NotificationIcon::Info, 1.f)->show();
        }
        else if (buttonKey == "restore") {
            restoreNow(true);
        }
        else if (buttonKey == "clear") {
            g_queue.clear();
            updatePending();
            contador::writeOutput();
            Notification::create("Cola de canjes vaciada", NotificationIcon::Info, 1.f)->show();
        }
    }).leak();
}
