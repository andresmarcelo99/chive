//
// Created by Marcelo Garcia on 11/20/26.
//

#include "ClientAgent.h"

#include <QDateTime>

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

int ClientAgent::logCount() const {
    return logCount_;
}

QString ClientAgent::logLine(int i) const {
    int oldest = (logNext_ - logCount_ + LOG_SIZE) % LOG_SIZE;
    return log_[(oldest + i) % LOG_SIZE];
}

void ClientAgent::onConnected() {
    send(Message(Message::MsgType::AUTH, nodeId_, 0,0,0, QSysInfo::machineHostName()+ ":clave"));
    log(QString("conectado a " + server()));
    telTimer_.start(1000);
    emit changed();
}

void ClientAgent::onDisconnected() {
    if (retrying_) {
        return;
    }
    retrying_ = true;
    log(QString("desconectado, reintentando en 2s"));
    telTimer_.stop();
    emit changed();
    QTimer::singleShot(2000, this, [this] {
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
    send(Message(Message::MsgType::TEL, nodeId_, cpu, ram, latency, "-"));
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
        if (!Message::parse(line, msg, err)) {
            log("x " + err);
            continue;
        }
        if (msg.getMsgType() == Message::MsgType::HB) {
            send(Message(Message::MsgType::PONG, nodeId_, 0, 0, 0, msg.getPayload()));
        }
    }
}

void ClientAgent::send(const Message &msg) {
    auto s = msg.serialize();
    log(QString(s.trimmed()));
    socket_.write(s.toUtf8());
}

void ClientAgent::log(const QString &text) {
    QString time = QDateTime::currentDateTime().toString("HH:mm:ss");
    log_[logNext_] = time + " " + text;
    logNext_ = (logNext_ + 1) % LOG_SIZE;
    if (logCount_ < LOG_SIZE) {
        logCount_++;
    }
    emit changed();
}