//
// Created by Marcelo Garcia on 11/20/26.
//

#ifndef CHIVE_CLIENTAGENT_H
#define CHIVE_CLIENTAGENT_H
#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QRandomGenerator>
#include <QSysInfo>
#include "protocol/Message.h"
#include "protocol/MessageBuffer.h"


class ClientAgent : public QObject{
    Q_OBJECT
public:
    void start(const QString &host, quint16 port, const QString &nodeId);
    bool isConnected() const;
    QString nodeId() const;
    QString server() const;
    static constexpr int LOG_SIZE = 50;
    int logCount() const;
    QString logLine(int i) const;

    signals:
    void changed();


private:
    void onConnected();
    void onDisconnected();
    void sendTelemetry();
    void onReadyRead();
    void send(const Message &msg);

    QTcpSocket socket_;
    QTimer telTimer_;
    QString host_;
    quint16 port_ = 0;
    QString nodeId_;
    void log(const QString &text);
    QString log_[LOG_SIZE];
    int logNext_ = 0;
    int logCount_ = 0;
    bool retrying_ = false;
    MessageBuffer buffer_;

};


#endif //CHIVE_CLIENTAGENT_H
