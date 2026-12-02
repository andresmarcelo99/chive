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

#include "SocketWorker.h"


class IdsServer: public QObject {
    Q_OBJECT
public:
    IdsServer() = default;
    ~IdsServer() = default;
    QTcpServer server_;

    void start(quint16 port);
    const ClientList& getClientList() const;
    const AlertStack& getAlertStack() const;
    int connections() const;
    QString error() const;

signals:
    void changed();


private:
    ClientList clientList_;
    AlertStack alertStack_;
    QString serverError_;
    int connections_ = 0;

    void handleMessage(SocketWorker *worker, const Message &msg);
    void handleFinished(SocketWorker *worker);
};


#endif //CHIVE_IDSSERVER_H
