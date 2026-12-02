//
// Created by Marcelo Garcia on 11/20/26.
//

#include "IdsServer.h"
#include <QTcpSocket>
#include <QDateTime>

void IdsServer::start(quint16 port) {
    bool tcpServer = server_.listen(QHostAddress::Any, port);
    if (!tcpServer) {
        serverError_ = server_.errorString();
    }
    connect(&server_, &QTcpServer::newConnection, [this] {
        while (server_.hasPendingConnections()) {
            QTcpSocket *socket = server_.nextPendingConnection();
            auto *worker = new SocketWorker(socket, this);
            connections_++;
            emit changed();

            connect(worker, &SocketWorker::messageReceived, this, [this, worker](const Message &msg) {
                handleMessage(worker, msg);
            });
            connect(worker, &SocketWorker::finished, this, [this, worker] {
                handleFinished(worker);
            });

            // connect(socket, &QTcpSocket::disconnected, [this, socket] {
            //    connections_--;
            //     emit changed();
            //     socket->deleteLater();
            // });
        }
    });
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

void IdsServer::handleMessage(SocketWorker *worker, const Message &msg) {
    if (msg.getMsgType() == Message::MsgType::AUTH && worker->nodeId() == "") {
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
            return;
        }
    }
}

void IdsServer::handleFinished(SocketWorker *worker) {
    if (worker->nodeId() != "") {
        clientList_.remove(worker->nodeId());
    }
    connections_--;
    emit changed();
    worker->deleteLater();
}

