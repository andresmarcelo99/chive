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
            ftxui::text(" q salir") | ftxui::dim,
        }) | ftxui::border;
    });

    view |= ftxui::CatchEvent([&](ftxui::Event e) {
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

    return ftxui::hbox({
        ftxui::vbox({
            ftxui::text("Agente:   " + agent_.nodeId().toStdString()),
            ftxui::text("Servidor: " + agent_.server().toStdString()),
        }),
        ftxui::filler(),
        status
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
