#pragma once
#include <string>

// Estado compartido entre el contador (main.cpp) y los íconos aleatorios (RandomIcons.cpp).
namespace contador {
    inline std::string g_randomBy;     // quién canjeó los últimos íconos aleatorios
    inline long long g_randomAt = 0;   // cuándo se aplicaron (el overlay lo usa para mostrar el aviso)
    inline int g_randomPending = 0;    // canjes en cola esperando el siguiente intento

    long long nowMs();
    void writeOutput();
}

class PlayLayer;

// Íconos aleatorios (RandomIcons.cpp). Se llaman desde el único hook de PlayLayer en main.cpp,
// porque enganchar la misma función dos veces en el mismo mod no es confiable.
namespace random_icons {
    void beforeReset();                 // lee canjes y, si hay uno en cola, sortea el kit
    void afterReset(PlayLayer* layer);  // aplica el kit al jugador ya reiniciado
    void onUpdate();                    // revisa canjes.txt cada 0.5 s
    void onQuit();                      // regresa tus íconos si así está configurado
}
