//
// Created by Marcelo Garcia on 11/20/26.
//

#include "IdsServer.h"
#include <QTcpSocket>

void IdsServer::start(quint16 port) {
    bool tcpServer = server_.listen(QHostAddress::Any, port);
    if (!tcpServer) {
        serverError_ = server_.errorString();
    }
    connect(&server_, &QTcpServer::newConnection, [this] {
        while (server_.hasPendingConnections()) {
            QTcpSocket *socket = server_.nextPendingConnection();
            connections_++;
            emit changed();

            connect(socket, &QTcpSocket::disconnected, [this, socket] {
               connections_--;
                emit changed();
                socket->deleteLater();
            });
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

