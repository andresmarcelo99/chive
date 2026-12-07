//
// Created by Marcelo Garcia on 12/2/26.
//

#ifndef CHIVE_SOCKETWORKER_H
#define CHIVE_SOCKETWORKER_H
#include <QObject>
#include <QTcpSocket>
#include <QString>

#include "protocol/Message.h"
#include "protocol/MessageBuffer.h"


class SocketWorker : public QObject {
    Q_OBJECT
public:
    SocketWorker(QTcpSocket *socket, QObject *parent = nullptr);
    QString nodeId() const;
    void setNodeId(const QString &id);
    QTcpSocket *socket() const;
    qint64 latency() const;
    void setLatency(qint64 latency);

    signals:
    void messageReceived(const Message &msg);
    void invalidLine(const QString &line, const QString &error);
    void finished();

private:
    void onReadyRead();

    QTcpSocket *socket_;
    MessageBuffer buffer_;
    QString nodeId_;
    qint64 latency_ = 0;

};



#endif //CHIVE_SOCKETWORKER_H
