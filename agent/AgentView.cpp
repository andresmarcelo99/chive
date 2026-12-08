//
// Created by Marcelo Garcia on 11/20/26.
//

#include "AgentView.h"
#include "common/TuiLoop.h"

AgentView::AgentView(ClientAgent &client): agent_(client) {}

int AgentView::run() {
    auto screen = ftxui::ScreenInteractive::Fullscreen();
    QObject::connect(&agent_, &ClientAgent::changed, [&] {
        screen.PostEvent(ftxui::Event::Custom);
    });

    auto view = ftxui::Renderer([&] {
        return ftxui::vbox({
            header(),
            ftxui::window(ftxui::text(" Tramas enviadas "), sent()) | ftxui::flex,
            ftxui::text("  n normal · f flood · l lag · a fuerza bruta · q salir") | ftxui::dim,
        }) | ftxui::border;
    });

    view |= ftxui::CatchEvent([&](ftxui::Event e) {
       if (e == ftxui::Event::Character('n')) {
            agent_.simulateNormal();
       }
       if (e == ftxui::Event::Character('l')) {
            agent_.simulateLag();
       }
       if (e == ftxui::Event::Character('f')) {
            agent_.simulateFlood();
       }
       if (e == ftxui::Event::Character('a')) {
            agent_.simulateBruteForce();
       }
       if (e == ftxui::Event::Character('q')) {
           screen.Exit();
           return true;
       }
        return false;
    });

    return runTui(screen, view);
}

ftxui::Element AgentView::header() {
    ftxui::Element status;
    if (agent_.isConnected()) {
        status = ftxui::text("● Conectado") | ftxui::color(ftxui::Color::Green);
    }else {
        status = ftxui::text("● Desconectado") | ftxui::color(ftxui::Color::Red);
    }

    ftxui::Element mode;
    if (agent_.getMode() == "Normal") {
        mode = ftxui::text("▲ Normal") | ftxui::color(ftxui::Color::BlueViolet);
    }
    if (agent_.getMode() == "Flood") {
        mode = ftxui::text("▲ Flood") | ftxui::color(ftxui::Color::Orange3);
    }
    if (agent_.getMode() == "Brute Force") {
        mode = ftxui::text("▲ Brute Force") | ftxui::color(ftxui::Color::DarkMagenta);
    }
    if (agent_.getMode() == "Lag") {
        mode = ftxui::text("▲ Lag") | ftxui::color(ftxui::Color::DeepPink2);
    }
    if (agent_.getMode() == "Quarantine") {
        mode = ftxui::text("▲ Quarantine") | ftxui::color(ftxui::Color::LightSalmon1);
    }

    return ftxui::hbox({
        ftxui::vbox({
            ftxui::text("Agente:   " + agent_.nodeId().toStdString()),
            ftxui::text("Servidor: " + agent_.server().toStdString()),
            ftxui::text("Nivel:    " + (agent_.level() == 0 ? std::string("-") : std::to_string(agent_.level()))
                        + (agent_.level() == 3 ? "  (telemetría por UDP)" : "")),
        }),
        ftxui::filler(),
        ftxui::vbox({
        status,
        mode
        })
    }) | ftxui::border;
}


ftxui::Element AgentView::sent() {
    ftxui::Elements lines;

    const EventLog &log = agent_.getLog();
    for ( int i = 0; i <log.count(); i++) {
        QString l = log.line(i);
        auto t = ftxui::text(l.toStdString());
        lines.push_back(t);
    }

    if (!lines.empty()) {
        lines.back() = lines.back() | ftxui::focus;
    }

    return ftxui::vbox(lines) | ftxui::frame | ftxui::flex;
}
