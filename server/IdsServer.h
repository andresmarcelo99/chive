//
// Created by Marcelo Garcia on 11/20/26.
//

#ifndef CHIVE_IDSSERVER_H
#define CHIVE_IDSSERVER_H
#include <QTcpServer>
#include <QString>
#include <QTimer>
#include <QUdpSocket>

#include "RuleEngine.h"
#include "ServerState.h"
#include "SocketWorker.h"
#include "common/Config.h"
#include "protocol/Cipher.h"

// Parte de red del servidor: acepta agentes, le da un hilo a cada uno,
// manda el heartbeat y les envia tramas. El analisis lo hace RuleEngine.
// Es dueño de ServerState; la vista lo lee con state().
class IdsServer : public QTcpServer {
    Q_OBJECT
public:
    explicit IdsServer(const Config &config);
    ~IdsServer() override;

    void start();
    void sendTo(qintptr socketDesc, const Message &msg);
    void closeConnection(qintptr socketDesc);
    void blockNode(const QString &id);
    void unblockNode(const QString &id);
    void setLevel(SecurityLevel level);
    SecurityLevel level() const;

    ServerState& state();
    int connections() const;
    QString error() const;
    quint16 port() const;
    quint16 udpPort() const;
    quint16 tcpPort() const;

signals:
    void changed();
    // Se conectan a todos los workers; cada uno revisa si el socketDesc es el suyo
    void sendRequested(qintptr socketDesc, const QByteArray &data);
    void closeRequested(qintptr socketDesc);

protected:
    void incomingConnection(qintptr socketDesc) override;

private:
    void onWorkerConnected(qintptr socketDesc, const QString &ip);
    void onWorkerDisconnected(qintptr socketDesc, const QString &ip);
    void heartbeatTick();
    void onUdpReadyRead();
    void log(const QString &text);

    const Config &config_;
    Cipher cipher_;   // cifra lo que se manda a los agentes (#15)
    QString serverError_;
    int connections_ = 0;
    QTimer hbTimer_;
    QUdpSocket udp_;   // telemetria rapida del nivel 3
    ServerState state_;
    RuleEngine engine_;   // va despues de state_ porque recibe una referencia a el
};


#endif //CHIVE_IDSSERVER_H
