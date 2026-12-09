//
// Created by Marcelo Garcia on 12/7/26.
//

#ifndef CHIVE_RULEENGINE_H
#define CHIVE_RULEENGINE_H
#include <QObject>
#include <QTimer>

#include "ServerState.h"
#include "common/Config.h"
#include "protocol/Message.h"

// Motor de analisis. Corre en el hilo principal: cada TICK_MS saca las tramas
// de PacketQueue en orden, actualiza las estructuras y dispara alertas en AlertStack.
class RuleEngine : public QObject {
    Q_OBJECT
public:
    static constexpr int TICK_MS = 50;

    RuleEngine(const Config &config, ServerState &state);

    void start();
    void drain();   // procesa todo lo que haya en la cola
    void onInvalidLine(qintptr socketDesc, const QString &ip, const QString &error);
    void quarantine(qintptr socketDesc, const QString &ip, const QString &reason);
    void raiseAlert(const QString &nodeId, const QString &ip, AlertType type, SeverityType sev, const QString &desc);

signals:
    void changed();
    // Ordenes para IdsServer (respuestas, cuarentena del nivel 3)
    void sendRequested(qintptr socketDesc, const Message &msg);
    void closeRequested(qintptr socketDesc);

private:
    void process(const PacketData &p);
    void handleAuth(const PacketData &p);
    void handleMsg(const PacketData &p);
    void handleTelemetry(const PacketData &p, ClientNode *node);
    void handlePong(const PacketData &p, ClientNode *node);
    void checkLatency(ClientNode *node);
    void checkFlood(ClientNode *node, qint64 arrivalMs);
    void checkBruteForce(const QString &ip, qintptr socketDesc, int failures);

    void log(const QString &text);

    const Config &config_;
    ServerState &state_;
    QTimer timer_;
};


#endif //CHIVE_RULEENGINE_H
