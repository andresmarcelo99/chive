//
// Created by Marcelo Garcia on 11/20/26.
//

#ifndef CHIVE_CLIENTAGENT_H
#define CHIVE_CLIENTAGENT_H
#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QUdpSocket>
#include <QRandomGenerator>
#include <QSysInfo>
#include "common/Config.h"
#include "common/EventLog.h"
#include "protocol/Cipher.h"
#include "protocol/Message.h"
#include "protocol/MessageBuffer.h"


class ClientAgent : public QObject{
    Q_OBJECT
public:
    static constexpr int TEL_INTERVAL_MS = 1000;
    static constexpr int TEL_FLOOD_MS = 50;
    static constexpr int RETRY_MS = 2000;
    static constexpr int QUARANTINE_RETRY_MS = 5000;
    static constexpr int LAG_MS = 500;

    explicit ClientAgent(const Config &config);
    ~ClientAgent() override;
    void start(const QString &host, quint16 port, const QString &nodeId);
    bool isConnected() const;
    QString nodeId() const;
    QString server() const;
    const EventLog& getLog() const;
    void simulateNormal();
    void simulateFlood();
    void simulateBruteForce();
    void simulateLag();
    void simulateMsg();
    QString getMode() const;
    bool isQuarantined() const;
    int level() const;

    signals:
    void changed();


private:
    void onConnected();
    void onDisconnected();
    void sendTelemetry();
    void onReadyRead();
    void send(const Message &msg);

    const Config &config_;
    Cipher cipher_;   // misma clave que el servidor (authKey) (#15)
    QTcpSocket socket_;
    QTimer telTimer_;
    QString host_;
    quint16 port_ = 0;
    QString nodeId_;
    void log(const QString &text);
    EventLog log_;
    bool retrying_ = false;
    MessageBuffer buffer_;
    QString mode_ = "Normal";
    bool quarantined_ = false;
    bool rejected_ = false;  // ID repetido: no reintenta
    int level_ = 0;       // lo manda el servidor con CMD NIVELn; 0 = todavia no se sabe
    QUdpSocket udp_;       // en el nivel 3 la telemetria va por aqui
};


#endif //CHIVE_CLIENTAGENT_H
