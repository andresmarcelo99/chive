//
// Created by Marcelo Garcia on 12/2/26.
//

#include "SocketWorker.h"

SocketWorker::SocketWorker(QTcpSocket *socket, QObject *parent) : QObject(parent), socket_(socket) {
    socket_->setParent(this);
    connect(socket_, &QTcpSocket::readyRead,  this, &SocketWorker::onReadyRead);
    connect(socket_, &QTcpSocket::disconnected, this, [&] {
        emit finished();
    });
}

QString SocketWorker::nodeId() const {
    return nodeId_;
}

void SocketWorker::setNodeId(const QString &id) {
    nodeId_ = id;
}

QTcpSocket * SocketWorker::socket() const {
    return socket_;
}

qint64 SocketWorker::latency() const {
    return latency_;
}

void SocketWorker::setLatency(qint64 latency) {
    latency_ = latency;
}

void SocketWorker::onReadyRead() {
    bool buffAppend = buffer_.append(socket_->readAll());
    if (!buffAppend) {
        emit invalidLine("", "linea es mayor a 512 bytes");
        return;
    }

    QString line;
    Message msg;
    QString err;
    while (buffer_.nextLine(line)) {
        if (Message::parse(line, msg, err)) {
            emit messageReceived(msg);
        }   else {
            emit invalidLine(line, err);
        }
    }
}
