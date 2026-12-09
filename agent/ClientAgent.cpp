//
// Created by Marcelo Garcia on 11/20/26.
//

#include "ClientAgent.h"

ClientAgent::ClientAgent(const Config &config) : config_(config), cipher_(config.authKey.toUtf8()) {}

ClientAgent::~ClientAgent() {
    // si no, disconnected() llega con el objeto a medio destruir
    socket_.disconnect(this);
    telTimer_.stop();
}

void ClientAgent::start(const QString &host, quint16 port, const QString &nodeId) {
    host_ = host;
    port_ = port;
    nodeId_ = nodeId;

    connect(&socket_, &QTcpSocket::connected, this, &ClientAgent::onConnected);
    connect(&socket_, &QTcpSocket::disconnected, this, &ClientAgent::onDisconnected);
    connect(&socket_, &QTcpSocket::errorOccurred, this, &ClientAgent::onDisconnected);
    connect(&telTimer_, &QTimer::timeout, this, &ClientAgent::sendTelemetry);
    connect(&socket_, &QTcpSocket::readyRead, this, &ClientAgent::onReadyRead);
    socket_.connectToHost(host_, port_);
}

bool ClientAgent::isConnected() const {
    return socket_.state() == QAbstractSocket::ConnectedState;
}

QString ClientAgent::nodeId() const {
    return nodeId_;
}

QString ClientAgent::server() const {
    return host_ + ":" + QString::number(port_);
}

const EventLog& ClientAgent::getLog() const {
    return log_;
}

void ClientAgent::simulateNormal() {
    mode_ = "Normal";
    telTimer_.setInterval(TEL_INTERVAL_MS);
}

void ClientAgent::simulateFlood() {
    mode_ = "Flood";
    telTimer_.setInterval(TEL_FLOOD_MS);
}

void ClientAgent::simulateBruteForce() {
    mode_ = "Brute Force";
    for (int i = 0; i <= 5; i++) {
        send(Message(Message::MsgType::AUTH, nodeId_, 0, 0, 0, QSysInfo::machineHostName() + ":badkey[" + QString::number(i) + "]" ));
    }
}

void ClientAgent::simulateLag() {
    mode_ = "Lag";
}

void ClientAgent::simulateMsg() {
    send(Message(Message::MsgType::MSG, nodeId_, 0, 0, 0 ,"hola:)"));
}

QString ClientAgent::getMode() const {
    return mode_;
}

bool ClientAgent::isQuarantined() const {
    return quarantined_;
}

int ClientAgent::level() const {
    return level_;
}

void ClientAgent::onConnected() {
    send(Message(Message::MsgType::AUTH, nodeId_, 0,0,0, QSysInfo::machineHostName() + ":" + config_.authKey));
    log(QString("conectado a " + server()));
    telTimer_.start(TEL_INTERVAL_MS);
    emit changed();
}

void ClientAgent::onDisconnected() {
    auto retryMs = RETRY_MS;
    if (retrying_) {
        return;
    }
    if (rejected_) {
        telTimer_.stop();
        emit changed();
        return;
    }
    if (quarantined_) {
        retryMs = QUARANTINE_RETRY_MS;
    }
    retrying_ = true;
    log(QString("desconectado, reintentando en " + QString::number(retryMs/1000) + "s"));
    telTimer_.stop();
    emit changed();
    QTimer::singleShot(retryMs, this, [this] {
        retrying_ = false;
        if (socket_.state() == QAbstractSocket::UnconnectedState) {
            socket_.connectToHost(host_, port_);
            }
        }
    );
}


void ClientAgent::sendTelemetry() {
    int cpu = QRandomGenerator::global()->bounded(5, 60);
    int ram = QRandomGenerator::global()->bounded(5, 60);
    int latency = QRandomGenerator::global()->bounded(5, 60);
    Message tel(Message::MsgType::TEL, nodeId_, cpu, ram, latency, "-");
    if (level_ != 3) {
        send(tel);
        return;
    }
    // Nivel 3: telemetria por UDP al mismo servidor (peerAddress ya es la IP resuelta)
    auto s = tel.serialize();
    log("udp " + QString(s.trimmed()));
    udp_.writeDatagram(cipher_.encrypt(s.trimmed().toUtf8()), socket_.peerAddress(), config_.udpPort);
}

void ClientAgent::onReadyRead() {
    bool buffAppend = buffer_.append(socket_.readAll());
    if (!buffAppend) {
        log("lines es mayor a 512 bytes");
        return;
    }

    QString line;
    Message msg;
    QString err;
    while (buffer_.nextLine(line)) {
        line = QString::fromUtf8(cipher_.decrypt(line.toUtf8()));
        if (!Message::parse(line, msg, err)) {
            log("x " + err);
            continue;
        }
        if (msg.getMsgType() == Message::MsgType::HB) {
            if (mode_=="Lag") {
                QTimer::singleShot(LAG_MS, this, [this, msg] {
                    send(Message(Message::MsgType::PONG, nodeId_, 0, 0, 0, msg.getPayload()));
                });
            }else {
                send(Message(Message::MsgType::PONG, nodeId_, 0, 0, 0, msg.getPayload()));
            }
        }
        if (msg.getMsgType() == Message::MsgType::CMD && msg.getPayload() == "ID_REPETIDO") {
            rejected_ = true;
            telTimer_.stop();
            mode_ = "ID repetido";
            log("x el ID " + nodeId_ + " ya esta en uso en el servidor; reinicia el agente con otro --id");
        }
        if (msg.getMsgType() == Message::MsgType::CMD && msg.getPayload() == "CUARENTENA") {
            telTimer_.stop();
            quarantined_ = true;
            mode_ = "Quarantine";
            log("x en cuarentena: el servidor bloqueo este agente");
        }
        if (msg.getMsgType() == Message::MsgType::CMD && msg.getPayload().startsWith("NIVEL")) {
            level_ = msg.getPayload().mid(5).toInt();
            log("el servidor esta en nivel " + QString::number(level_));
            emit changed();
        }
        if (msg.getMsgType() == Message::MsgType::CMD && msg.getPayload().startsWith("ACEPTADO") && quarantined_) {
            quarantined_ = false;
            mode_ = "Normal";
            log("desbloqueado del servidor");
            emit changed();
        }
    }
}

void ClientAgent::send(const Message &msg) {
    auto s = msg.serialize();
    log(QString(s.trimmed()));
    socket_.write(cipher_.encrypt(s.trimmed().toUtf8()) + '\n');
}

void ClientAgent::log(const QString &text) {
    log_.add(text);
    emit changed();
}