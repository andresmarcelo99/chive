//
// Created by Marcelo Garcia on 12/7/26.
//

#ifndef CHIVE_TUILOOP_H
#define CHIVE_TUILOOP_H
#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>

// Corre una pantalla FTXUI dentro del ciclo de eventos de Qt.
// Qt controla el hilo principal y un QTimer dibuja ~60 veces por segundo.
// Devuelve cuando el usuario sale de la pantalla.
int runTui(ftxui::ScreenInteractive &screen, ftxui::Component view);

#endif //CHIVE_TUILOOP_H
