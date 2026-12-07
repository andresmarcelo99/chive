//
// Created by Marcelo Garcia on 11/20/26.
//

#include "IdsServer.h"
#include <QTcpSocket>
#include <QDateTime>


void IdsServer::start(quint16 port) {
    bool tcpServer = server_.listen(QHostAddress::AnyIPv4, port);
    if (!tcpServer) {
        serverError_ = server_.errorString();
    }
    connect(&server_, &QTcpServer::newConnection, [this] {
        while (server_.hasPendingConnections()) {
            QTcpSocket *socket = server_.nextPendingConnection();
            auto *worker = new SocketWorker(socket, this);
            QString logMsg = QString(worker->socket()->peerAddress().toString() +" conectado");
            log(logMsg);
            connections_++;
            emit changed();
            connect(worker, &SocketWorker::messageReceived, this, [this, worker](const Message &msg) {
                handleMessage(worker, msg);
            });
            connect(worker, &SocketWorker::finished, this, [this, worker] {
                handleFinished(worker);
            });
            connect(worker, &SocketWorker::invalidLine, this, [this, worker] (const QString &, const QString &error){
                QString ip = worker->socket()->peerAddress().toString();
                log(ip + " x " + error);
                raiseAlert(worker, AlertType::ATTACK, SeverityType::LOW, error);
            });
        }
    });

    connect(&hbTimer_, &QTimer::timeout, this, &IdsServer::heartbeatTick);
    hbTimer_.start(HB_INTERVAL_MS);
}

int IdsServer::logCount() const {
    return logCount_;
}

QString IdsServer::logLine(int i) const {
    int oldest = (logNext_ - logCount_ + LOG_SIZE) % LOG_SIZE;
    return log_[(oldest + i) % LOG_SIZE];
}

const ClientList& IdsServer::getClientList() const {
    return clientList_;
}

const AlertStack& IdsServer::getAlertStack() const {
    return alertStack_;
}

int IdsServer::connections() const {
    return connections_;
}

QString IdsServer::error() const {
    return serverError_;
}

bool IdsServer::dismissTopAlert() {
    AlertData out;
    bool ok = alertStack_.pop(out);
    emit changed();
    return ok;
}

void IdsServer::clearAlerts() {
    alertStack_.clear();
    emit changed();
}

bool IdsServer::metricsFor(const QString &id, NodeMetric &out) const {
    return matrix_.findById(id, out);
}

void IdsServer::log(const QString &text) {
    QString time = QDateTime::currentDateTime().toString("HH:mm:ss");
    log_[logNext_] = time + " " + text;
    logNext_ = (logNext_ + 1) % LOG_SIZE;
    if (logCount_ < LOG_SIZE) {
        logCount_++;
    }
    emit changed();
}

void IdsServer::handleMessage(SocketWorker *worker, const Message &msg) {
    QString logMsg = QString(worker->socket()->peerAddress().toString() + " " + Message::msgTypeToString(msg.getMsgType())  + " ");
    log(logMsg + msg.getIdNode());
    if (msg.getMsgType() == Message::MsgType::AUTH && worker->nodeId().isEmpty()) {
        QString id = msg.getIdNode();
        auto ip = worker->socket()->peerAddress().toString();
        auto hostname = msg.getPayload().section(':', 0, 0);
        auto port = worker->socket()->peerPort();
        auto socketDesc = worker->socket()->socketDescriptor();
        auto lastHb = QDateTime::currentMSecsSinceEpoch();
        NodeData n = NodeData(id, ip, port, hostname, socketDesc, lastHb);
        if (clientList_.insert(n)) {
            worker->setNodeId(n.id);
            emit changed();
        }else {
            auto ip = worker->socket()->peerAddress().toString();
            QString logMsg = QString(ip + " x id repetido " + msg.getIdNode());
            log(logMsg);
            raiseAlert(worker, AlertType::ATTACK, SeverityType::MID, "id repetido " + msg.getIdNode());
        }
    }

    if (msg.getMsgType() == Message::MsgType::TEL && !worker->nodeId().isEmpty()) {
        NodeMetric m;
        m.cpu = msg.getCpu();
        m.ram = msg.getRam();
        m.latency = worker->latency();
        matrix_.updateNode(worker->nodeId(), m);
        emit changed();
    }

    if (msg.getMsgType() == Message::MsgType::PONG && !worker->nodeId().isEmpty()) {
        qint64 now = QDateTime::currentMSecsSinceEpoch();
        qint64 latency = now - msg.getPayload().toLongLong();
        ClientNode *n = clientList_.findById(worker->nodeId());
        if (n) {
            n->data.lastHb = now;
        }
        worker->setLatency(latency);
        emit changed();
    }
}

void IdsServer::handleFinished(SocketWorker *worker) {
    if (worker->nodeId() != "") {
        clientList_.remove(worker->nodeId());
        matrix_.clearRow(worker->nodeId());
    }
    connections_--;
    emit changed();
    auto ip = worker->socket()->peerAddress().toString();
    QString logMsg = QString(ip + " desconectado " + worker->nodeId());
    log(logMsg);
    worker->deleteLater();
}

void IdsServer::raiseAlert(SocketWorker *worker, AlertType type, SeverityType sev, const QString &desc) {
    QString ip = worker->socket()->peerAddress().toString();
    QString node = worker->nodeId().isEmpty() ? "? " + ip : worker->nodeId();
    alertStack_.push(AlertData(node, ip, desc, type, sev, QDateTime::currentMSecsSinceEpoch()));
    emit changed();
}

void IdsServer::heartbeatTick() {
    qint64 now = QDateTime::currentMSecsSinceEpoch();
    const auto workers = findChildren<SocketWorker *>();
    for (SocketWorker *w : workers) {
        if (w->nodeId().isEmpty()) continue;

        ClientNode *n = clientList_.findById(w->nodeId());
        if (!n) continue;

        if (now - n->data.lastHb > HB_TIMEOUT_MS) {
            log(w->socket()->peerAddress().toString() +" x timeout" + w->nodeId());
            w->socket()->abort();
            continue;
        }
        Message msg = Message(Message::MsgType::HB, w->nodeId(), 0, 0, 0, QString::number(now));
        w->socket()->write(msg.serialize().toUtf8());
    }
}

