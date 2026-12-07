//
// Created by Marcelo Garcia on 12/7/26.
//

#include "RuleEngine.h"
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

    if (msg.getMsgType() == Message::MsgType::TEL) {
        handleTelemetry(p, node);
    } else if (msg.getMsgType() == Message::MsgType::PONG) {
        handlePong(p, node);
    }
    // TODO (#11, #15): ATK y MSG
}

void RuleEngine::handleAuth(const PacketData &p) {
    // TODO (tarea 3): validar la clave: p.msg.getPayload().section(':', 1, 1) contra config_.authKey.
    //   Si es incorrecta: no registrar, int n = state_.authFailures.increment(p.srcIp), log y checkBruteForce(p.srcIp, n).
    //   Ojo: va antes del chequeo de "ya registrado", si no la fuerza bruta de un agente conectado no se cuenta.

    if (state_.clients.findBySocket(p.socketDesc) != nullptr) return;   // este socket ya se registro

    QString hostname = p.msg.getPayload().section(':', 0, 0);
    NodeData n{.id = p.msg.getIdNode(), .ip = p.srcIp, .port = p.srcPort, .hostname = hostname,
               .socketDesc = p.socketDesc, .lastHb = static_cast<quint64>(p.arrivalMs)};
    if (!state_.clients.insert(n)) {
        log(p.srcIp + " x id repetido " + p.msg.getIdNode());
        raiseAlert("? " + p.srcIp, p.srcIp, AlertType::ATTACK, SeverityType::MID, "id repetido " + p.msg.getIdNode());
        return;
    }
    emit changed();
}

void RuleEngine::handleTelemetry(const PacketData &p, ClientNode *node) {
    NodeMetric m;
    m.cpu = p.msg.getCpu();
    m.ram = p.msg.getRam();
    m.latency = node->data.latency;
    state_.matrix.updateNode(node->data.id, m);
    checkFlood(node, p.arrivalMs);
    emit changed();
}

void RuleEngine::handlePong(const PacketData &p, ClientNode *node) {
    // arrivalMs es cuando el worker recibio el PONG; si se usara "ahora",
    // la espera en la cola se sumaria a la latencia
    node->data.latency = p.arrivalMs - p.msg.getPayload().toLongLong();
    node->data.lastHb = p.arrivalMs;
    checkLatency(node);
    emit changed();
}

// TODO (#17): las reglas solo se aplican si config_.level >= SecurityLevel::LEVEL2

void RuleEngine::checkLatency(ClientNode *node) {
    // TODO (#13): si node->data.latency > config_.maxLatencyMs -> raiseAlert(LATENCY) y node->data.status = WARNING
    Q_UNUSED(node);
}

void RuleEngine::checkFlood(ClientNode *node, qint64 arrivalMs) {
    // TODO (#13): contar las tramas de cada nodo en una ventana de 1 s.
    //   Si pasa de config_.maxPacketsPerSec -> raiseAlert(FLOOD). Guardar el conteo en NodeMetric::packets
    Q_UNUSED(node);
    Q_UNUSED(arrivalMs);
}

void RuleEngine::checkBruteForce(const QString &ip, int failures) {
    // TODO (#13): si failures >= config_.maxAuthFailures -> raiseAlert(BRUTE)
    // TODO (#16, nivel 3): emit closeRequested(...) y agregar la IP a la lista negra
    Q_UNUSED(ip);
    Q_UNUSED(failures);
}

void RuleEngine::raiseAlert(const QString &nodeId, const QString &ip, AlertType type, SeverityType sev, const QString &desc) {
    state_.alerts.push(AlertData{.nodeId = nodeId, .srcIp = ip, .description = desc, .alertType = type,
                           .severity = sev, .datetime = QDateTime::currentMSecsSinceEpoch()});
    // TODO (#13): aviso sonoro con '\a'
    emit changed();
}

void RuleEngine::log(const QString &text) {
    state_.log.add(text);
    emit changed();
}
