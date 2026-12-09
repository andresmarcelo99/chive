//
// Created by Marcelo Garcia on 11/20/26.
//

#include "AgentView.h"
#include "common/TuiLoop.h"

AgentView::AgentView(ClientAgent &client): agent_(client) {}

static bool typeColor(const QString &type, ftxui::Color &out) {
    if (type == "TEL")  { out = ftxui::Color::Cyan;    return true; }
    if (type == "PONG") { out = ftxui::Color::Cornsilk1;    return true; }
    if (type == "AUTH") { out = ftxui::Color::Magenta; return true; }
    if (type == "MSG")  { out = ftxui::Color::Green;   return true; }
    if (type == "CMD")  { out = ftxui::Color::Yellow;  return true; }
    return false;
}

int AgentView::run() {
    auto screen = ftxui::ScreenInteractive::Fullscreen();
    // screen muere al salir de run()
    auto onChanged = QObject::connect(&agent_, &ClientAgent::changed, [&] {
        screen.PostEvent(ftxui::Event::Custom);
    });

    auto view = ftxui::Renderer([&] {
        return ftxui::vbox({
            header(),
            ftxui::window(ftxui::text(" Tramas enviadas "), sent()) | ftxui::flex,
            ftxui::text("  n normal · m mensaje · f flood · l lag · a fuerza bruta · q salir") | ftxui::dim,
        }) | ftxui::border;
    });

    view |= ftxui::CatchEvent([&](ftxui::Event e) {
       if (e == ftxui::Event::Character('n')) {
            agent_.simulateNormal();
       }
       if (e == ftxui::Event::Character('m')) {
            agent_.simulateMsg();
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

    int code = runTui(screen, view);
    QObject::disconnect(onChanged);
    return code;
}

ftxui::Element AgentView::header() {
    ftxui::Element status;
    if (agent_.isConnected()) {
        status = ftxui::text("● Conectado") | ftxui::color(ftxui::Color::Green);
    }else {
        status = ftxui::text("● Desconectado") | ftxui::color(ftxui::Color::Red);
    }

    // nunca nulo, si no FTXUI se cae
    ftxui::Element mode = ftxui::text("▲ " + agent_.getMode().toStdString());
    if (agent_.getMode() == "ID repetido") {
        mode = ftxui::text("▲ ID repetido") | ftxui::color(ftxui::Color::Red);
    }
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
        const int bar = l.indexOf('|');
        const int start = l.lastIndexOf(' ', bar) + 1;   // where the type word begins
        ftxui::Color c;
        ftxui::Element t;
        if (bar > 0 && typeColor(l.mid(start, bar - start), c)) {
            t = ftxui::hbox({
                ftxui::text(l.left(start).toStdString()),
                ftxui::text(l.mid(start, bar - start).toStdString()) | ftxui::bold | ftxui::color(c),
                ftxui::text(l.mid(bar).toStdString()),
            });
        } else {
            t = ftxui::text(l.toStdString());
        }
        lines.push_back(t);
    }

    if (!lines.empty()) {
        lines.back() = lines.back() | ftxui::focus;
    }

    return ftxui::vbox(lines) | ftxui::frame | ftxui::flex;
}
