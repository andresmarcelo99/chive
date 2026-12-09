#include "ServerView.h"
#include "common/TuiLoop.h"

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
        case NodeStatus::UNDER_ATTACK: return "Bajo ataque";
    }
    return "?";
}
static ftxui::Color statusColor(NodeStatus s) {
    switch (s) {
        case NodeStatus::ACTIVE:       return ftxui::Color::Green;
        case NodeStatus::WARNING:      return ftxui::Color::Yellow;
        case NodeStatus::BLOCKED:      return ftxui::Color::Red;
        case NodeStatus::DISCONNECTED: return ftxui::Color::GrayDark;
        case NodeStatus::UNDER_ATTACK: return ftxui::Color::Orange1;
    }
    return ftxui::Color::Default;
}
static std::string levelText(SecurityLevel l) {
    switch (l) {
        case SecurityLevel::LEVEL1: return "Nivel 1 · Monitoreo";
        case SecurityLevel::LEVEL2: return "Nivel 2 · Detección";
        case SecurityLevel::LEVEL3: return "Nivel 3 · Defensa activa";
    }
    return "?";
}
static ftxui::Color levelColor(SecurityLevel l) {
    switch (l) {
        case SecurityLevel::LEVEL1: return ftxui::Color::Green;
        case SecurityLevel::LEVEL2: return ftxui::Color::Yellow;
        case SecurityLevel::LEVEL3: return ftxui::Color::Red;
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
static bool typeColor(const QString &type, ftxui::Color &out) {
    if (type == "TEL")  { out = ftxui::Color::Cyan;    return true; }
    if (type == "PONG") { out = ftxui::Color::Cornsilk1;    return true; }
    if (type == "AUTH") { out = ftxui::Color::Magenta; return true; }
    if (type == "MSG")  { out = ftxui::Color::Green;   return true; }
    if (type == "CMD")  { out = ftxui::Color::Yellow;  return true; }
    return false;
}

int ServerView::run() {
    auto screen = ftxui::ScreenInteractive::Fullscreen();
    // screen muere al salir de run()
    auto onChanged = QObject::connect(&server_, &IdsServer::changed, [&] {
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
        ftxui::text(" ↑↓ navegar   1/2/3 nivel   b bloquear/desbloquear   d borrar alerta   c limpiar   q salir") | ftxui::dim,
        }) | ftxui::border;
    });

    view |= ftxui::CatchEvent([&](ftxui::Event e) {
        if (e == ftxui::Event::Character('q')) {
            screen.Exit();
            return true;
        }
        if (e == ftxui::Event::Character('b')) {
            int i = 0;
            for (const ClientNode *n = server_.state().clients.head(); n!=nullptr; n = n->next){
                if (i==sel_) {
                    if (n->data.status==NodeStatus::BLOCKED) {
                        server_.unblockNode(n->data.id);
                    }else {
                        server_.blockNode(n->data.id);
                    }
                    break;
                }
                i++;
            }
            return true;
        }

        // Selector de nivel (#17)
        if (e == ftxui::Event::Character('1')) {
            server_.setLevel(SecurityLevel::LEVEL1);
            return true;
        }
        if (e == ftxui::Event::Character('2')) {
            server_.setLevel(SecurityLevel::LEVEL2);
            return true;
        }
        if (e == ftxui::Event::Character('3')) {
            server_.setLevel(SecurityLevel::LEVEL3);
            return true;
        }

        if (e == ftxui::Event::Character('d')) {
            AlertData discard;
            server_.state().alerts.pop(discard);
            return true;
        }

        if (e == ftxui::Event::Character('c')) {
            server_.state().alerts.clear();
            return true;
        }

        int count = server_.state().clients.count();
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
    int code = runTui(screen, view);
    QObject::disconnect(onChanged);
    return code;
}

ftxui::Element ServerView::console() {
    ftxui::Elements lines;
    const EventLog &log = server_.state().log;
    for ( int i = 0; i <log.count(); i++) {
        QString l = log.line(i);
        QStringList parts = l.split(' ');
        ftxui::Color c;
        ftxui::Element t;
        if (l.contains(" x ")) {
            t = ftxui::text(l.toStdString()) | ftxui::color(ftxui::Color::Red);
        } else if (parts.size() >= 4 && typeColor(parts[2], c)) {
            // "HH:mm:ss ip TIPO id": solo el tipo va en color
            t = ftxui::hbox({
                ftxui::text((parts[0] + " " + parts[1] + " ").toStdString()),
                ftxui::text(parts[2].toStdString()) | ftxui::bold | ftxui::color(c),
                ftxui::text((" " + parts.mid(3).join(' ')).toStdString()),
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

ftxui::Element ServerView::alerts() {
    ftxui::Elements lines;
    for (const AlertNode *n = server_.state().alerts.head(); n!=nullptr; n=n->next) {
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
    int agents = server_.state().clients.count();
    int sockets = server_.connections();

    return ftxui::hbox({
        ftxui::vbox({
            ftxui::text(server_.error().isEmpty() ? "Servidor: 0.0.0.0:" + std::to_string(server_.port()) : server_.error().toStdString()),
            ftxui::text("Conexiones:  " + std::to_string(sockets)),
            ftxui::text("Agentes:  " + std::to_string(agents)),
        }),
        ftxui::filler(),
        ftxui::vbox({
            ftxui::text("▲ " + levelText(server_.level())) | ftxui::bold | ftxui::color(levelColor(server_.level())),
            ftxui::text("UDP: " + std::to_string(server_.udpPort())) | ftxui::dim,
            ftxui::text("TCP: " + std::to_string(server_.tcpPort())) | ftxui::dim,
        }),
    }) | ftxui::border;
}

ftxui::Element ServerView::table() {
    const ClientList &list = server_.state().clients;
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
        rows.push_back(ftxui::text("Esperando agentes en el puerto " + std::to_string(server_.port())) |ftxui::dim);
    }

    return vbox(rows) | ftxui::vscroll_indicator | ftxui::frame | ftxui::flex;
}

ftxui::Element ServerView::traffic() {
    ftxui::Elements rows;
    for (const ClientNode *n = server_.state().clients.head(); n!=nullptr; n=n->next) {
        NodeMetric m;
        if (!server_.state().matrix.findById(n->data.id, m)) continue;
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

