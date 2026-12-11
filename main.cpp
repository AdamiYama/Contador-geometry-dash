// Contador de Sección (OBS) - mod de Geode para Geometry Dash 2.2091
//
// Cada vez que en un intento pasas el % objetivo, suma +1 y escribe:
//   contador.json  -> lo lee el overlay HTML (fuente de navegador de OBS)
//   contador.txt   -> por si prefieres una fuente de Texto de OBS ("Leer desde archivo")
// Los archivos quedan en la carpeta de guardado del mod (botón "Abrir carpeta del overlay").

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/loader/ModEvent.hpp>
#include <Geode/ui/Notification.hpp>

#include <algorithm>
#include <chrono>
#include <string>
#include <string_view>

#include "OverlayHtml.hpp"
#include "Shared.hpp"

using namespace geode::prelude;

namespace {

struct State {
    bool inLevel = false;
    bool active = false;
    std::string levelName;
    std::string levelKey;   // "id" o "local:<nombre>" para niveles sin ID
    int levelId = 0;
    float percent = 0.f;
    float best = 0.f;
    int attempts = 0;       // intentos en esta sesión, en este nivel
    int sessionCount = 0;   // veces que pasaste el % en esta sesión
    long long lastHit = 0;  // marca de tiempo del último +1 (el overlay la usa para animar)
    int lastWrittenTenth = -1;
    long long lastWriteMs = 0;
};

State g;

using contador::nowMs;
using contador::writeOutput;

float targetPercent() {
    auto t = static_cast<float>(Mod::get()->getSettingValue<double>("target-percent"));
    return std::clamp(t, 0.f, 100.f);
}

std::string countKey() {
    return fmt::format("count|{}|{:.1f}", g.levelKey, targetPercent());
}

int getCount() {
    if (g.levelKey.empty()) return 0;
    return Mod::get()->getSavedValue<int>(countKey(), 0);
}

void setCount(int value) {
    if (g.levelKey.empty()) return;
    Mod::get()->setSavedValue<int>(countKey(), value);
}

std::string jsonEscape(std::string_view s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': break;
            case '\t': out += ' '; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) out += ' ';
                else out += c;
        }
    }
    return out;
}

void replaceAll(std::string& str, std::string_view from, std::string_view to) {
    if (from.empty()) return;
    size_t pos = 0;
    while ((pos = str.find(from, pos)) != std::string::npos) {
        str.replace(pos, from.size(), to);
        pos += to.size();
    }
}

std::string fmtPct(float v) {
    auto s = fmt::format("{:.1f}", v);
    if (s.size() > 2 && s.ends_with(".0")) s.resize(s.size() - 2);
    return s;
}

void resetCounter() {
    setCount(0);
    g.sessionCount = 0;
    g.attempts = 0;
    g.best = 0.f;
    g.lastHit = 0;
    writeOutput();
    Notification::create("Contador reiniciado", NotificationIcon::Info, 1.f)->show();
}

} // namespace

long long contador::nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

void contador::writeOutput() {
    auto dir = Mod::get()->getSaveDir();
    int count = getCount();
    float target = targetPercent();

    auto json = fmt::format(
        "{{\"inLevel\":{},\"active\":{},\"level\":\"{}\",\"levelId\":{},\"percent\":{:.2f},"
        "\"target\":{:.1f},\"count\":{},\"session\":{},\"attempts\":{},\"best\":{:.2f},"
        "\"lastHit\":{},\"label\":\"{}\",\"randomBy\":\"{}\",\"randomAt\":{},"
        "\"randomPending\":{},\"updated\":{}}}",
        g.inLevel, g.active, jsonEscape(g.levelName), g.levelId, g.percent,
        target, count, g.sessionCount, g.attempts, g.best,
        g.lastHit, jsonEscape(Mod::get()->getSettingValue<std::string>("label")),
        jsonEscape(contador::g_randomBy), contador::g_randomAt, contador::g_randomPending, nowMs()
    );
    if (file::writeString(dir / "contador.json", json).isErr()) {
        log::warn("No se pudo escribir contador.json");
    }

    auto text = Mod::get()->getSettingValue<std::string>("text-format");
    replaceAll(text, "{count}", std::to_string(count));
    replaceAll(text, "{target}", fmtPct(target));
    replaceAll(text, "{session}", std::to_string(g.sessionCount));
    replaceAll(text, "{attempts}", std::to_string(g.attempts));
    replaceAll(text, "{best}", fmtPct(g.best));
    replaceAll(text, "{level}", g.levelName);
    if (file::writeString(dir / "contador.txt", text).isErr()) {
        log::warn("No se pudo escribir contador.txt");
    }

    g.lastWrittenTenth = static_cast<int>(g.percent * 10.f);
    g.lastWriteMs = nowMs();
}


class $modify(ContadorPlayLayer, PlayLayer) {
    struct Fields {
        float startPct = 0.f;   // % donde empezó el intento (0 normal, >0 con start pos/checkpoint)
        bool counted = false;   // ya se contó en este intento
        bool setup = false;
    };

    void setupLevel() {
        if (m_fields->setup || !m_level) return;
        m_fields->setup = true;

        int id = m_level->m_levelID.value();
        std::string name = m_level->m_levelName;
        std::string key = id > 0 ? std::to_string(id) : "local:" + name;

        // Al cambiar de nivel se reinician las estadísticas de la sesión.
        if (key != g.levelKey) {
            g.attempts = 0;
            g.sessionCount = 0;
            g.best = 0.f;
            g.lastHit = 0;
        }
        g.levelKey = key;
        g.levelId = id;
        g.levelName = name;
        g.inLevel = true;
    }

    bool countsHere() {
        if (m_isPlatformer) return false;
        if (m_isPracticeMode && !Mod::get()->getSettingValue<bool>("count-practice")) return false;
        auto filter = Mod::get()->getSettingValue<int64_t>("level-id");
        if (filter != 0 && filter != g.levelId) return false;
        return true;
    }

    void checkHit(float pct) {
        auto fields = m_fields.self();
        if (fields->counted) return;

        float target = targetPercent();
        if (fields->startPct >= target) return; // empezaste después del objetivo: no cuenta
        if (!Mod::get()->getSettingValue<bool>("count-startpos") && fields->startPct > 0.5f) return;
        if (!countsHere()) return;
        if (pct < target) return;

        fields->counted = true;
        setCount(getCount() + 1);
        g.sessionCount++;
        g.lastHit = nowMs();
        writeOutput();

        if (Mod::get()->getSettingValue<bool>("show-notification")) {
            Notification::create(
                fmt::format("+1  (pasaste el {}%: {} veces)", fmtPct(target), getCount()),
                NotificationIcon::Success, 1.f
            )->show();
        }
    }

    void resetLevel() {
        random_icons::beforeReset();
        PlayLayer::resetLevel();
        this->setupLevel();
        random_icons::afterReset(this);

        float start = this->getCurrentPercent();
        m_fields->startPct = start;
        m_fields->counted = false;

        g.attempts++;
        g.percent = start;
        g.active = this->countsHere();
        writeOutput();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        this->setupLevel();

        float pct = this->getCurrentPercent();
        g.percent = pct;
        g.best = std::max(g.best, pct);
        g.active = this->countsHere();

        this->checkHit(pct);
        random_icons::onUpdate();

        // Escribe como máximo ~10 veces por segundo y solo si cambió el porcentaje.
        int tenth = static_cast<int>(pct * 10.f);
        if (tenth != g.lastWrittenTenth && nowMs() - g.lastWriteMs >= 100) {
            writeOutput();
        }
    }

    void levelComplete() {
        g.percent = 100.f;
        g.best = 100.f;
        this->checkHit(100.f);
        PlayLayer::levelComplete();
    }

    void onQuit() {
        g.inLevel = false;
        g.active = false;
        g.percent = 0.f;
        writeOutput();
        random_icons::onQuit();
        PlayLayer::onQuit();
    }
};

$on_mod(Loaded) {
    auto dir = Mod::get()->getSaveDir();

    // Deja el overlay listo en la carpeta del mod (no lo sobrescribe si ya existe,
    // así puedes personalizarlo; bórralo para que se regenere).
    auto overlayPath = dir / "overlay.html";
    log::info("Carpeta del mod: {}", dir.string());
    if (!overlayPath.exists()) {
        if (file::writeString(overlayPath, overlay_html::get()).isErr()) {
            log::warn("No se pudo crear overlay.html");
        }
    }
    writeOutput();

    listenForSettingChanges<double>("target-percent", [](double) { writeOutput(); });
    listenForSettingChanges<int64_t>("level-id", [](int64_t) { writeOutput(); });
    listenForSettingChanges<std::string>("label", [](std::string) { writeOutput(); });
    listenForSettingChanges<std::string>("text-format", [](std::string) { writeOutput(); });

    ButtonSettingPressedEventV3(Mod::get(), "acciones").listen([](auto buttonKey) {
        if (buttonKey == "open-folder") {
            file::openFolder(Mod::get()->getSaveDir());
        }
        else if (buttonKey == "reset") {
            resetCounter();
        }
    }).leak();

    KeybindSettingPressedEventV3(Mod::get(), "reset-key").listen(
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) resetCounter();
            return true; // consumir la tecla para que no llegue al juego
        }
    ).leak();
}
