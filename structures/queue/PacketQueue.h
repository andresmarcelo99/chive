//
// Created by Marcelo Garcia on 11/23/26.
//

#ifndef CHIVE_PACKETQUEUE_H
#define CHIVE_PACKETQUEUE_H
#include <QMutex>
#include <QString>
#include "protocol/Message.h"

struct PacketData {
    Message msg;
    QString srcIp;
    quint16 srcPort = 0;
    qintptr socketDesc = 0;   // identifica la conexion (y el SocketWorker) de donde vino
    qint64 arrivalMs = 0;     // cuando la recibio el worker, no cuando la procesa el motor
};

struct PacketNode {
    PacketData data;
    PacketNode *next = nullptr;
};


// La comparten los hilos de los SocketWorker (encolan) y el RuleEngine (desencola),
// por eso cada operacion se protege con un QMutex
class PacketQueue {
public:
    static constexpr int MAX_QUEUE_SIZE = 1024;
    PacketQueue() = default;
    ~PacketQueue();

    PacketQueue(const PacketQueue&) = delete;
    PacketQueue& operator=(const PacketQueue&) = delete;

    bool dequeue(PacketData &out);
    bool enqueue(const PacketData &d);
    bool isEmpty();
    qint64 size() const;
    void clear();


private:
    PacketNode* front_ = nullptr;
    PacketNode* back_ = nullptr;
    qint64 counter_ = 0;
    mutable QMutex mutex_;
};


#endif //CHIVE_PACKETQUEUE_H
