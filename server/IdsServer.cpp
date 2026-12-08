//
// Created by Marcelo Garcia on 11/20/26.
//

#include "IdsServer.h"
#include <QDateTime>
#include <QNetworkDatagram>
#include <QThread>

IdsServer::IdsServer(const Config &config)
    : config_(config),
      cipher_(config.authKey.toUtf8()),
      engine_(config, state_) {
    connect(&engine_, &RuleEngine::changed, this, &IdsServer::changed);
    connect(&engine_, &RuleEngine::sendRequested, this, &IdsServer::sendTo);
    connect(&engine_, &RuleEngine::closeRequested, this, &IdsServer::closeConnection);
}

IdsServer::~IdsServer() {
    close();   // deja de aceptar conexiones
    hbTimer_.stop();
    // Detener cada hilo antes de que se destruya state_.queue, porque los workers la usan.
    // Al terminar el hilo, su worker (y el socket, que es su hijo) se libera con deleteLater
    const auto threads = findChildren<QThread *>();
    for (QThread *t : threads) {
        t->quit();
        t->wait();
    }
}

void IdsServer::start() {
    if (!listen(QHostAddress::AnyIPv4, config_.tcpPort)) {
        serverError_ = errorString();
    }
    connect(&hbTimer_, &QTimer::timeout, this, &IdsServer::heartbeatTick);
    hbTimer_.start(config_.hbIntervalMs);
    engine_.start();
    state_.log.openFile(config_.logPath);
    state_.blacklist.loadFromFile(config_.blacklistPath);
    state_.level = config_.level;

    if (!udp_.bind(QHostAddress::AnyIPv4, config_.udpPort)) {
        log("x no se pudo abrir el puerto UDP " + QString::number(config_.udpPort));
    }
    connect(&udp_, &QUdpSocket::readyRead, this, &IdsServer::onUdpReadyRead);
}

void IdsServer::onUdpReadyRead() {
    // UDP no tiene conexion ni hilo propio: cada datagrama es una trama completa.
    // Corre en el hilo principal y mete la trama en la misma cola que los SocketWorker.
    while (udp_.hasPendingDatagrams()) {
        QNetworkDatagram d = udp_.receiveDatagram();
        QString ip = QHostAddress(d.senderAddress().toIPv4Address()).toString();
        if (state_.blacklist.contains(ip)) continue;

        QString line = QString::fromUtf8(cipher_.decrypt(d.data().trimmed()));
        Message msg;
        QString err;
        if (!Message::parse(line, msg, err)) {
            engine_.onInvalidLine(-1, ip, "udp: " + err);
            continue;
        }
        // Solo cuenta si viene de un agente ya registrado por TCP con ese ID y desde esa IP
        ClientNode *n = state_.clients.findById(msg.getIdNode());
        if (n == nullptr || n->data.ip != ip || msg.getMsgType() != Message::MsgType::TEL) {
            log(ip + " x udp de un nodo no registrado " + msg.getIdNode());
            continue;
        }
        PacketData p{.msg = msg, .srcIp = ip, .srcPort = static_cast<quint16>(d.senderPort()), .socketDesc = n->data.socketDesc,
                     .arrivalMs = QDateTime::currentMSecsSinceEpoch()};
        state_.queue.enqueue(p);
    }
}

void IdsServer::setLevel(SecurityLevel level) {
    state_.level = level;
    QString payload = "NIVEL" + QString::number(static_cast<int>(level));
    log("nivel de seguridad: " + QString::number(static_cast<int>(level)));
    for (const ClientNode *n = state_.clients.head(); n != nullptr; n = n->next) {
        if (n->data.status == NodeStatus::BLOCKED) {
            continue;
        }
        sendTo(n->data.socketDesc, Message(Message::MsgType::CMD, n->data.id, 0, 0, 0, payload));
    }
}

SecurityLevel IdsServer::level() const {
    return state_.level;
}

void IdsServer::incomingConnection(qintptr socketDesc) {
    // Un hilo por agente. El worker se mueve al hilo y crea su socket alla (SocketWorker::start)
    auto *thread = new QThread(this);
    auto *worker = new SocketWorker(socketDesc, state_.queue, config_.authKey.toUtf8());
    worker->moveToThread(thread);

    connect(thread, &QThread::started, worker, &SocketWorker::start);

    // worker -> hilo principal
    connect(worker, &SocketWorker::connected, this, &IdsServer::onWorkerConnected, Qt::QueuedConnection);
    connect(worker, &SocketWorker::disconnected, this, &IdsServer::onWorkerDisconnected, Qt::QueuedConnection);
    connect(worker, &SocketWorker::invalidLine, &engine_, &RuleEngine::onInvalidLine, Qt::QueuedConnection);

    // hilo principal -> worker
    connect(this, &IdsServer::sendRequested, worker, &SocketWorker::sendTo, Qt::QueuedConnection);
    connect(this, &IdsServer::closeRequested, worker, &SocketWorker::closeConnection, Qt::QueuedConnection);

    // Al desconectarse se detiene el hilo, y al terminar se liberan el worker y el hilo
    connect(worker, &SocketWorker::disconnected, thread, &QThread::quit);
    connect(thread, &QThread::finished, worker, &QObject::deleteLater);
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);

    connections_++;
    thread->start();
}

void IdsServer::onWorkerConnected(qintptr socketDesc, const QString &ip) {
    if (state_.blacklist.contains(ip)) {
        log(ip + " x rechazado (lista negra)");
        emit closeRequested(socketDesc);
        return;
    }
    log(ip + " conectado");
}

void IdsServer::onWorkerDisconnected(qintptr socketDesc, const QString &ip) {
    // Primero procesar lo que el agente dejo en la cola;
    // si no, un AUTH atrasado lo volveria a registrar despues de borrarlo
    engine_.drain();

    QString id;
    ClientNode *n = state_.clients.findBySocket(socketDesc);
    if (n != nullptr) {
        id = n->data.id;
        state_.matrix.clearRow(id);
        if (n->data.status == NodeStatus::BLOCKED) {
            n->data.socketDesc = -1;
        }else {
            state_.clients.remove(id);
        }
    }
    connections_--;
    log(ip + " desconectado " + id);
}

void IdsServer::heartbeatTick() {
    qint64 now = QDateTime::currentMSecsSinceEpoch();
    for (const ClientNode *n = state_.clients.head(); n != nullptr; n = n->next) {
        if (n->data.status == NodeStatus::BLOCKED) {
            continue;
        }
        if (now - static_cast<qint64>(n->data.lastHb) > config_.hbTimeoutMs) {
            // El worker cierra el socket y avisa con disconnected -> onWorkerDisconnected lo saca de la lista
            log(n->data.ip + " x timeout " + n->data.id);
            closeConnection(n->data.socketDesc);
            continue;
        }
        sendTo(n->data.socketDesc, Message(Message::MsgType::HB, n->data.id, 0, 0, 0, QString::number(now)));
    }
}

void IdsServer::sendTo(qintptr socketDesc, const Message &msg) {
    // Se cifra la linea sin el '\n'; el '\n' va afuera para que el otro lado pueda cortar la trama
    emit sendRequested(socketDesc, cipher_.encrypt(msg.serialize().trimmed().toUtf8()) + '\n');
}

void IdsServer::closeConnection(qintptr socketDesc) {
    emit closeRequested(socketDesc);
}

void IdsServer::blockNode(const QString &id) {
    auto n = state_.clients.findById(id);
    if (n == nullptr) {
        return;
    }
    engine_.raiseAlert(id, n->data.ip, AlertType::ATTACK, SeverityType::HIGH, "bloqueo manual");
    engine_.quarantine(n->data.socketDesc, n->data.ip, "manual");
}

void IdsServer::unblockNode(const QString &id) {
    auto n = state_.clients.findById(id);
    if (n == nullptr) {
        return;
    }
    const auto ip = n->data.ip;
    const auto tmpId = n->data.id;
    state_.blacklist.remove(ip);
    state_.blacklist.saveToFile(config_.blacklistPath);
    state_.authFailures.remove(ip);
    state_.clients.remove(id);
    log(ip + " desbloqueado " + tmpId);
}

ServerState& IdsServer::state() {
    return state_;
}

int IdsServer::connections() const {
    return connections_;
}

QString IdsServer::error() const {
    return serverError_;
}

quint16 IdsServer::port() const {
    return config_.tcpPort;
}

quint16 IdsServer::udpPort() const {
    return config_.udpPort;
}

quint16 IdsServer::tcpPort() const {
    return config_.tcpPort;
}

void IdsServer::log(const QString &text) {
    state_.log.add(text);
    emit changed();
}
