//
// Created by Marcelo Garcia on 11/20/26.
//

#include "AgentView.h"

#include <QCoreApplication>

AgentView::AgentView(ClientAgent &client): agent_(client) {}

int AgentView::runAgentClient() {
    displayAgentClient();
    return 0;
}

void AgentView::displayAgentClient() {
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

    ftxui::Loop loop(&screen, view);
    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, [&] {
        loop.RunOnce();
        if (loop.HasQuitted()) {
            QCoreApplication::quit();
        }
    });
    timer.start(16);
    QCoreApplication::exec();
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

    for ( int i = 0; i <agent_.logCount(); i++) {
        QString l = agent_.logLine(i);
        auto t = ftxui::text(l.toStdString());
        lines.push_back(t);
    }

    if (!lines.empty()) {
        lines.back() = lines.back() | ftxui::focus;
    }

    return ftxui::vbox(lines) | ftxui::frame | ftxui::flex;
}
