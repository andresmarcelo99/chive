#include "ServerView.h"
#include <ftxui/ftxui.hpp>
#include <ftxui/component/loop.hpp>

#include <QCoreApplication>
#include <QTimer>

ServerView::ServerView(IdsServer &server): server_(server) {}

static std::string severityText(SeverityType s) {
    switch (s) {
        case SeverityType::LOW:  return "BAJA";
        case SeverityType::MID:  return "MEDIA";
        case SeverityType::HIGH: return "ALTA";
    }
    return "?";
}

static ftxui::Color severityColor(SeverityType s) {
    switch (s) {
        case SeverityType::LOW:  return ftxui::Color::Yellow;
        case SeverityType::MID:  return ftxui::Color::Orange1;
        case SeverityType::HIGH: return ftxui::Color::Red;
    }
    return ftxui::Color::Default;
}


static std::string statusText(NodeStatus s) {
    switch (s) {
        case NodeStatus::ACTIVE:       return "Activo";
        case NodeStatus::WARNING:      return "Advertencia";
        case NodeStatus::BLOCKED:      return "Bloqueado";
        case NodeStatus::DISCONNECTED: return "Desconectado";
    }
    return "?";
}

static ftxui::Color statusColor(NodeStatus s) {
    switch (s) {
        case NodeStatus::ACTIVE:       return ftxui::Color::Green;
        case NodeStatus::WARNING:      return ftxui::Color::Yellow;
        case NodeStatus::BLOCKED:      return ftxui::Color::Red;
        case NodeStatus::DISCONNECTED: return ftxui::Color::GrayDark;
    }
    return ftxui::Color::Default;
}
static ftxui::Color gaugeStatusColor(const int percent) {

    if (percent < 60) {
        return  ftxui::Color::Green;
    }

    if (percent <85) {
        return ftxui::Color::Yellow;
    }

    return ftxui::Color::Red;
}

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
            ftxui::window(ftxui::text(" Tráfico "), traffic()),
        }) | ftxui::flex,
            ftxui::window(ftxui::text(" Alertas críticas "), alerts()) | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 40),
        }) | ftxui::flex,
        ftxui::window(ftxui::text(" Consola de tramas "), console()) | ftxui::size(ftxui::HEIGHT, ftxui::EQUAL, 8),
        ftxui::text(" ↑↓ navegar   b bloquear   c limpiar   ? ayuda   q salir") | ftxui::dim,
        }) | ftxui::border;
    });

    view |= ftxui::CatchEvent([&](ftxui::Event e) {
        if (e == ftxui::Event::Character('q')) {
            screen.Exit();
            return true;
        }

        if (e == ftxui::Event::Character('d')) {
            server_.dismissTopAlert();
            return true;
        }

        if (e == ftxui::Event::Character('c')) {
            server_.clearAlerts();
            return true;
        }

        int count = server_.getClientList().count();
        if (e == ftxui::Event::ArrowDown && sel_ < count - 1) {
            sel_++;
            return true;
        }
        if (e == ftxui::Event::ArrowUp && sel_ > 0 ) {
            sel_--;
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

ftxui::Element ServerView::console() {
    ftxui::Elements lines;

    for ( int i = 0; i <server_.logCount(); i++) {
        QString l = server_.logLine(i);
        auto t = ftxui::text(l.toStdString());
        if (l.contains(" x ")) {
            t = t | ftxui::color(ftxui::Color::Red);
        }
        lines.push_back(t);
    }

    if (!lines.empty()) {
        lines.back() = lines.back() | ftxui::focus;
    }

    return ftxui::vbox(lines) | ftxui::frame | ftxui::flex;
}

ftxui::Element ServerView::alerts() {
    ftxui::Elements lines;
    for (const AlertNode *n = server_.getAlertStack().head(); n!=nullptr; n=n->next_) {
        const AlertData &a = n->data;
        lines.push_back(ftxui::vbox({
        ftxui::text("["+severityText(a.severity)+"] " + a.nodeId.toStdString()) | ftxui::bold | ftxui::color(severityColor(a.severity)),
            ftxui::paragraph(a.description.toStdString())
        }));
    }
    if (lines.empty()) {
        lines.push_back(ftxui::text("Sin Alertas") | ftxui::dim);
    }
    return ftxui::vbox(lines) | ftxui::yframe | ftxui::flex;
}

ftxui::Element ServerView::header() {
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
    const ClientList &list = server_.getClientList();
    if (sel_ >= list.count()) {
        sel_ = 0;
    }
    auto col = [](const std::string &t, int w) {
        return ftxui::text(t) | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, w);
    };

    ftxui::Elements rows;
    rows.push_back(ftxui::hbox({
        col("ID", 14), col("IP", 16), col("HOSTNAME", 16), ftxui::text("ESTADO") | ftxui::flex,
        }) | ftxui::bold | ftxui::color(ftxui::Color::Cyan));

    int i = 0;
    for (const ClientNode *n = list.head(); n!=nullptr; n=n->next) {
        auto row = ftxui::hbox({
            col(n->data.id.toStdString(), 14),
            col(n->data.ip.toStdString(), 16),
            col(n->data.hostname.toStdString(), 16),
            ftxui::text(statusText(n->data.status)) | ftxui::color(statusColor(n->data.status))|ftxui::flex
        });
        if (i == this->sel_) row = row | ftxui::inverted | ftxui::focus;
        rows.push_back(row);
        i++;
    }

    if (list.count() == 0) {
        rows.push_back(ftxui::text("Esperando agentes en el puerto 8080") |ftxui::dim);
    }

    return vbox(rows) | ftxui::vscroll_indicator | ftxui::frame | ftxui::flex;
}

ftxui::Element ServerView::traffic() {
    ftxui::Elements rows;
    for (const ClientNode *n = server_.getClientList().head(); n!=nullptr; n=n->next) {
        NodeMetric m;
        if (!server_.metricsFor(n->data.id, m)) continue;
        auto bar = [](qint64 percent) {
            return ftxui::hbox({
                ftxui::gauge(percent / 100.0f) | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 20) | ftxui::color(gaugeStatusColor(percent)),
                    ftxui::text(" " + std::to_string(percent) + "%") | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 6),
            });
        };
        rows.push_back(ftxui::hbox({
            ftxui::text(n->data.id.toStdString()) | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 14),
            ftxui::text("CPU "), bar(m.cpu),
            ftxui::text(" RAM "), bar(m.ram),
            ftxui::text("  LAT " + std::to_string(m.latency) + " ms"),
        }));
    }
    if (rows.empty()) {
        rows.push_back(ftxui::text("Sin telemetria todavia") | ftxui::dim);
    }

    return ftxui::vbox(rows);
}

