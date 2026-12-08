//
// Created by Marcelo Garcia on 12/2/26.
//

#include "SocketWorker.h"
#include <QDateTime>

SocketWorker::SocketWorker(qintptr socketDesc, PacketQueue &queue, const QByteArray &key)
    : socketDesc_(socketDesc), queue_(queue), cipher_(key) {}

void SocketWorker::start() {
    // El socket se crea aqui y no en el constructor: un QTcpSocket
    // solo se puede usar en el hilo donde se creo
    socket_ = new QTcpSocket(this);
    if (!socket_->setSocketDescriptor(socketDesc_)) {
        emit disconnected(socketDesc_, "?");
        return;
    }
    ip_ = socket_->peerAddress().toString();
    port_ = socket_->peerPort();

    connect(socket_, &QTcpSocket::readyRead, this, &SocketWorker::onReadyRead);
    connect(socket_, &QTcpSocket::disconnected, this, [this] {
        emit disconnected(socketDesc_, ip_);
    });
    emit connected(socketDesc_, ip_);
}

void SocketWorker::sendTo(qintptr socketDesc, const QByteArray &data) {
    // IdsServer le avisa a todos los workers; solo responde el dueño de ese socket
    if (socketDesc != socketDesc_ || socket_ == nullptr) return;
    if (socket_->state() != QAbstractSocket::ConnectedState) return;
    socket_->write(data);
}

void SocketWorker::closeConnection(qintptr socketDesc) {
    if (socketDesc != socketDesc_ || socket_ == nullptr) return;
    socket_->flush();
    socket_->abort();
}

void SocketWorker::onReadyRead() {
    bool buffAppend = buffer_.append(socket_->readAll());
    if (!buffAppend) {
        emit invalidLine(socketDesc_, ip_, "linea es mayor a 512 bytes");
        return;
    }

    QString line;
    Message msg;
    QString err;
    while (buffer_.nextLine(line)) {
        // Sin la clave correcta sale basura y parse la rechaza
        line = QString::fromUtf8(cipher_.decrypt(line.toUtf8()));
        if (!Message::parse(line, msg, err)) {
            emit invalidLine(socketDesc_, ip_, err);
            continue;
        }
        PacketData p{.msg = msg, .srcIp = ip_, .srcPort = port_, .socketDesc = socketDesc_,
                     .arrivalMs = QDateTime::currentMSecsSinceEpoch()};
        if (!queue_.enqueue(p)) {
            emit invalidLine(socketDesc_, ip_, "cola llena, trama descartada");
        }
    }
}
