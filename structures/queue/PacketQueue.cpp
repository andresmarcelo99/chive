//
// Created by Marcelo Garcia on 11/23/26.
//

#include "PacketQueue.h"
#include <QMutexLocker>

PacketQueue::~PacketQueue() {
    clear();
}

bool PacketQueue::dequeue(PacketData &out) {
    QMutexLocker locker(&mutex_);
    if (front_ == nullptr) {
        return false;
    }
    PacketNode *tmp = front_;
    front_ = front_->next;
    if (front_ == nullptr) {
        back_ = nullptr;
    }
    out = tmp->data;
    delete tmp;
    counter_--;
    return true;
}

bool PacketQueue::enqueue(const PacketData &d) {
    QMutexLocker locker(&mutex_);
    if (counter_ == MAX_QUEUE_SIZE) {
        return false;
    }
    auto* pn = new PacketNode{d};

    if (front_ == nullptr) {
        front_ = pn;
        back_ = pn;
    }else {
        back_->next = pn;
        back_ = pn;
    }
    counter_++;
    return true;
}

bool PacketQueue::isEmpty() {
    QMutexLocker locker(&mutex_);
    return front_ == nullptr;
}

qint64 PacketQueue::size() const {
    QMutexLocker locker(&mutex_);
    return counter_;
}

void PacketQueue::clear() {
    // sin locker aqui: dequeue() ya lo toma en cada vuelta (QMutex no es recursivo)
    PacketData discard;
    while (dequeue(discard));
}
