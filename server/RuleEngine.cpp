//
// Created by Marcelo Garcia on 12/7/26.
//

#include "RuleEngine.h"

#include <iostream>
#include <QDateTime>

RuleEngine::RuleEngine(const Config &config, ServerState &state) : config_(config), state_(state) {}

void RuleEngine::start() {
    connect(&timer_, &QTimer::timeout, this, &RuleEngine::drain);
    timer_.start(TICK_MS);
}

void RuleEngine::drain() {
    PacketData p;
    while (state_.queue.dequeue(p)) {
        process(p);
    }
}

void RuleEngine::onInvalidLine(qintptr socketDesc, const QString &ip, const QString &error) {
    log(ip + " x " + error);
    if (state_.level < SecurityLevel::LEVEL2) return;
    ClientNode *node = state_.clients.findBySocket(socketDesc);
    QString nodeId = node != nullptr ? node->data.id : "? " + ip;
    raiseAlert(nodeId, ip, AlertType::ATTACK, SeverityType::LOW, error);
}

void RuleEngine::process(const PacketData &p) {
    const Message &msg = p.msg;
    log(p.srcIp + " " + Message::msgTypeToString(msg.getMsgType()) + " " + msg.getIdNode());

    if (msg.getMsgType() == Message::MsgType::AUTH) {
        handleAuth(p);
        return;
    }

    // El resto de tramas solo cuentan si ese socket ya se registro con AUTH
    ClientNode *node = state_.clients.findBySocket(p.socketDesc);
    if (node == nullptr) return;

    if (node->data.status == NodeStatus::BLOCKED) {
        return;
    }

    if (msg.getMsgType() == Message::MsgType::TEL) {
        handleTelemetry(p, node);
    } else if (msg.getMsgType() == Message::MsgType::PONG) {
        handlePong(p, node);
    }else if (msg.getMsgType() == Message::MsgType::MSG) {
        handleMsg(p);
    }
    // ATK no se procesa: un IDS detecta los ataques por su comportamiento (flood,
    // AUTH fallidos, latencia), no porque el atacante los anuncie. Queda reservado en el protocolo
}

void RuleEngine::handleAuth(const PacketData &p) {
    if (state_.blacklist.contains(p.srcIp)) {
        emit closeRequested(p.socketDesc);
        return;
    }
    if (p.msg.getPayload().section(':', 1, 1) != config_.authKey) {
        const int n = state_.authFailures.increment(p.srcIp);
        log("x intento fallido de autenticacion #" + QString::number(n) + " ip: " + p.srcIp);
        if (state_.level >= SecurityLevel::LEVEL2) {
            checkBruteForce(p.srcIp, p.socketDesc, n);
        }
        return;
    }
    if (state_.clients.findBySocket(p.socketDesc) != nullptr) return;   // este socket ya se registro

    QString hostname = p.msg.getPayload().section(':', 0, 0);
    NodeData n{.id = p.msg.getIdNode(), .ip = p.srcIp, .port = p.srcPort, .hostname = hostname,
               .socketDesc = p.socketDesc, .lastHb = static_cast<quint64>(p.arrivalMs)};
    if (!state_.clients.insert(n)) {
        log(p.srcIp + " x id repetido " + p.msg.getIdNode());
        raiseAlert("? " + p.srcIp, p.srcIp, AlertType::ATTACK, SeverityType::MID, "id repetido " + p.msg.getIdNode());
        // abierto nunca haria timeout
        emit sendRequested(p.socketDesc, Message(Message::MsgType::CMD, n.id, 0, 0, 0, "ID_REPETIDO"));
        emit closeRequested(p.socketDesc);
        return;
    }
    // Se le avisa al agente en que nivel esta el servidor (en el 3 manda la telemetria por UDP)
    emit sendRequested(p.socketDesc, Message(Message::MsgType::CMD, n.id, 0, 0, 0,
                                             "NIVEL" + QString::number(static_cast<int>(state_.level))));
    emit sendRequested(p.socketDesc, Message(Message::MsgType::CMD, n.id, 0, 0, 0, "ACEPTADO"));
    emit changed();
}

void RuleEngine::handleMsg(const PacketData &p) {
    log("msg recibido de nodo: " + p.msg.getIdNode() + "| mensaje: " + p.msg.getPayload());
}

void RuleEngine::handleTelemetry(const PacketData &p, ClientNode *node) {
    NodeMetric m;
    m.cpu = p.msg.getCpu();
    m.ram = p.msg.getRam();
    m.latency = node->data.latency;
    state_.matrix.updateNode(node->data.id, m);
    if (state_.level >= SecurityLevel::LEVEL2) {
        checkFlood(node, p.arrivalMs);
    }
    emit changed();
}

void RuleEngine::handlePong(const PacketData &p, ClientNode *node) {
    // arrivalMs es cuando el worker recibio el PONG; si se usara "ahora",
    // la espera en la cola se sumaria a la latencia
    node->data.latency = p.arrivalMs - p.msg.getPayload().toLongLong();
    node->data.lastHb = p.arrivalMs;
    if (state_.level >= SecurityLevel::LEVEL2) {
        checkLatency(node);
    }
    emit changed();
}

void RuleEngine::checkLatency(ClientNode *node) {
    auto &d = node->data;
    if (d.latency > config_.maxLatencyMs) {
        raiseAlert(d.id, d.ip, AlertType::LATENCY, SeverityType::MID, QString("latencia alta de: " + QString::number(d.latency)));
        d.status = NodeStatus::WARNING;
    }else if (d.status == NodeStatus::WARNING){
        d.status = NodeStatus::ACTIVE;
    }
}

void RuleEngine::checkFlood(ClientNode *node, qint64 arrivalMs) {
    CountWindow &cw = node->data.cw;
    if (arrivalMs - cw.start >= 1000) {
        if (cw.qty <= config_.maxPacketsPerSec && node->data.status == NodeStatus::UNDER_ATTACK) {
            node->data.status = NodeStatus::ACTIVE;
        }
        cw.start = arrivalMs;
        cw.qty = 0;
    }
    cw.qty++;
    if (cw.qty == config_.maxPacketsPerSec + 1) {
        node->data.status = NodeStatus::UNDER_ATTACK;
        raiseAlert(node->data.id, node->data.ip, AlertType::FLOOD, SeverityType::HIGH,
                   "flood: mas de " + QString::number(config_.maxPacketsPerSec) + " paquetes/s");
        if (state_.level == SecurityLevel::LEVEL3) {
            quarantine(node->data.socketDesc, node->data.ip, "flood");
        }
    }
}

void RuleEngine::checkBruteForce(const QString &ip, qintptr socketDesc, int failures) {
    if (failures >= config_.maxAuthFailures) {
        raiseAlert("? " + ip, ip, AlertType::BRUTE, SeverityType::HIGH, QString("fuerza bruta: " + QString::number(failures) + " intentos fallidos"));
        if (state_.level == SecurityLevel::LEVEL3) {
            quarantine(socketDesc, ip, "fuerza bruta");
        }
    }
}

void RuleEngine::quarantine(qintptr socketDesc, const QString &ip, const QString &reason) {
    ClientNode *node = state_.clients.findBySocket(socketDesc);
    QString id = "servidor";
    if (node != nullptr) {
        id = node->data.id;
        node->data.status = NodeStatus::BLOCKED;
    }
    emit sendRequested(socketDesc, Message(Message::MsgType::CMD, id, 0, 0, 0, "CUARENTENA"));
    if (!state_.blacklist.contains(ip)) {
        state_.blacklist.increment(ip);
        state_.blacklist.saveToFile(config_.blacklistPath);
    }
    log(ip + " x cuarentena (" + reason + ") " + id);
    emit closeRequested(socketDesc);

}

void RuleEngine::raiseAlert(const QString &nodeId, const QString &ip, AlertType type, SeverityType sev, const QString &desc) {
    state_.alerts.push(AlertData{.nodeId = nodeId, .srcIp = ip, .description = desc, .alertType = type,
                           .severity = sev, .datetime = QDateTime::currentMSecsSinceEpoch()});
    std::cout << '\a' << std::flush;
    emit changed();
}

void RuleEngine::log(const QString &text) {
    state_.log.add(text);
    emit changed();
}
