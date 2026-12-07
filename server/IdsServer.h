//
// Created by Marcelo Garcia on 11/20/26.
//

#ifndef CHIVE_IDSSERVER_H
#define CHIVE_IDSSERVER_H
#include "structures/linkedlist/ClientList.h"
#include "structures/stack/AlertStack.h"
#include <QObject>
#include <QTcpServer>
#include <QString>
#include <QTimer>

#include "SocketWorker.h"
#include "structures/matrix/NodeMetric.h"
#include "structures/matrix/TelemetryMatrix.h"


class IdsServer: public QObject {
    Q_OBJECT
public:
    IdsServer() = default;
    ~IdsServer() = default;

    QTcpServer server_;
    static constexpr int LOG_SIZE = 50;
    int logCount() const;
    QString logLine(int i) const;

    void start(quint16 port);
    const ClientList& getClientList() const;
    const AlertStack& getAlertStack() const;
    int connections() const;
    QString error() const;
    bool dismissTopAlert();
    void clearAlerts();
    bool metricsFor(const QString &id, NodeMetric &out) const;

signals:
    void changed();


private:
    ClientList clientList_;
    AlertStack alertStack_;
    QString serverError_;
    int connections_ = 0;
    void log(const QString &text);
    QString log_[LOG_SIZE];
    int logNext_ = 0;
    int logCount_ = 0;
    TelemetryMatrix matrix_{16, 30}; // 16 nodos y 30 muestras
    QTimer hbTimer_;
    static constexpr int HB_INTERVAL_MS = 2000;
    static constexpr int HB_TIMEOUT_MS  = 6000;

    void handleMessage(SocketWorker *worker, const Message &msg);
    void handleFinished(SocketWorker *worker);
    void raiseAlert(SocketWorker *worker, AlertType type, SeverityType sev, const QString &desc);
    void heartbeatTick();
};


#endif //CHIVE_IDSSERVER_H
