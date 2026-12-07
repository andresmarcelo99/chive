//
// Created by Marcelo Garcia on 11/23/26.
//

#ifndef CHIVE_CLIENTLIST_H
#define CHIVE_CLIENTLIST_H
#include <QString>
#include "common/Types.h"

struct NodeData {
    QString id;
    QString ip;
    quint16 port = 0;
    QString hostname;
    NodeStatus status = NodeStatus::ACTIVE;
    qintptr socketDesc = 0;
    quint64 lastHb = 0;
    qint64 latency = 0;
};

struct ClientNode {
    NodeData data;
    ClientNode *next = nullptr;
};


class ClientList {
public:
    ClientList() = default;
    ~ClientList();

    ClientList(const ClientList&) = delete;
    ClientList& operator=(const ClientList&) = delete;

    bool insert(const NodeData &data);
    ClientNode* findById(const QString &id);
    ClientNode* findBySocket(qintptr socketDesc);
    bool remove(const QString &id);
    int count() const;
    const ClientNode* head() const;

private:
    ClientNode *head_ = nullptr;
    ClientNode *tail_ = nullptr;
};


#endif //CHIVE_CLIENTLIST_H
