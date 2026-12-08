//
// Created by Marcelo Garcia on 12/2/26.
//

#ifndef CHIVE_SOCKETWORKER_H
#define CHIVE_SOCKETWORKER_H
#include <QObject>
#include <QTcpSocket>
#include <QString>

#include "protocol/Cipher.h"
#include "protocol/MessageBuffer.h"
#include "structures/queue/PacketQueue.h"

// Atiende a un agente. Vive en su propio QThread (ver IdsServer::incomingConnection):
// lee bytes, los corta en lineas, las parsea y las encola en PacketQueue.
// No toma decisiones; eso lo hace el RuleEngine en el hilo principal.
class SocketWorker : public QObject {
    Q_OBJECT
public:
    SocketWorker(qintptr socketDesc, PacketQueue &queue, const QByteArray &key);

    void start();   // corre ya dentro del hilo del worker
    void sendTo(qintptr socketDesc, const QByteArray &data);
    void closeConnection(qintptr socketDesc);

signals:
    void connected(qintptr socketDesc, const QString &ip);
    void disconnected(qintptr socketDesc, const QString &ip);
    void invalidLine(qintptr socketDesc, const QString &ip, const QString &error);

private:
    void onReadyRead();

    qintptr socketDesc_;
    PacketQueue &queue_;
    Cipher cipher_;   // copia propia de cada worker, asi no se comparte entre hilos
    QTcpSocket *socket_ = nullptr;
    MessageBuffer buffer_;
    QString ip_;
    quint16 port_ = 0;
};


#endif //CHIVE_SOCKETWORKER_H
