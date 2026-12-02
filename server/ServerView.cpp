#include "ServerView.h"
#include <ftxui/ftxui.hpp>
#include <ftxui/component/loop.hpp>

#include <QCoreApplication>
#include <QTimer>

ServerView::ServerView(IdsServer &server): server_(server) {}

int ServerView::runServer() {
    displayServer();
    return 0;
}

void ServerView::displayServer() {
    auto screen = ftxui::ScreenInteractive::Fullscreen();
    QObject::connect(&server_, &IdsServer::changed, [&] {
        screen.PostEvent(ftxui::Event::Custom);
    });

    auto view = ftxui::Renderer([&] {
    return ftxui::vbox({
        header(),
        ftxui::hbox({
        ftxui::vbox({
            window(ftxui::text(" Mapa de nodos "), table()) | ftxui::flex,
            ftxui::window(ftxui::text(" Tráfico "), ftxui::text("TODO")),
        }) | ftxui::flex,
            ftxui::window(ftxui::text(" Alertas críticas "), ftxui::text("TODO")) | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 30),
        }) | ftxui::flex,
        ftxui::window(ftxui::text(" Consola de tramas "), ftxui::text("TODO")) | ftxui::size(ftxui::HEIGHT, ftxui::EQUAL, 8),
        ftxui::text(" ↑↓ navegar   b bloquear   c limpiar   ? ayuda   q salir") | ftxui::dim,
        }) | ftxui::border;
    });

    view |= ftxui::CatchEvent([&](ftxui::Event e) {
        if (e == ftxui::Event::Character('q')) {
            screen.Exit();
            return true;
        }
        return false;
    });
    // Qt controla el hilo principal, FTXUI solo dibuja en cada tick del timer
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

ftxui::Element ServerView::header() {
    //TODO agent size
    int agents = server_.getClientList().count();
    int sockets = server_.connections();

    return ftxui::hbox({
        ftxui::vbox({
            ftxui::text(server_.error().isEmpty() ? "Servidor: 0.0.0.0:8080" : server_.error().toStdString()),
            ftxui::text("Conexiones:  " + std::to_string(sockets)),
            ftxui::text("Agentes:  " + std::to_string(agents)),
        }),
        ftxui::filler(),
        ftxui::vbox({
            ftxui::text("<:> comando   </> filtrar") | ftxui::dim,
            ftxui::text("<j/k> mover   <d> borrar   <q> salir") | ftxui::dim,
        }),
    }) | ftxui::border;
}

ftxui::Element ServerView::table() {
    //TODO agent size
    int agentSize = 3;

    ftxui::Elements rows;
    rows.push_back(ftxui::hbox({
        ftxui::text("NOMBRE") | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 14),
        ftxui::text("ESTADO") | ftxui::flex,
    }) | ftxui::bold | ftxui::color(ftxui::Color::Cyan));

    for (int i = 0; i < agentSize; ++i) {
        auto row = ftxui::hbox({
            ftxui::text("TODO") | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 14),
            ftxui::text("TODO") | ftxui::flex,
        });
        if (i == this->sel_) row = row | ftxui::inverted | ftxui::focus;
        rows.push_back(row);
        }
    return vbox(rows) | ftxui::vscroll_indicator | ftxui::frame | ftxui::flex;
}

