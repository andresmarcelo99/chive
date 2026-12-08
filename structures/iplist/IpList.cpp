//
// Created by Marcelo Garcia on 12/7/26.
//

#include "IpList.h"

#include <fstream>

IpList::~IpList() {
    auto *curr = head_;
    while (curr != nullptr) {
        IpNode *tmp = curr;
        curr = curr->next;
        delete tmp;
    }
    head_ = nullptr;
    tail_ = nullptr;
}

int IpList::increment(const QString &ip) {
    auto *curr = head_;
    while (curr != nullptr) {
        if (curr->ip == ip) {
            return ++curr->count;
        }
        curr = curr->next;
    }

    auto *newIp = new IpNode();
    newIp->ip = ip;
    newIp->count = 1;
    newIp->next = nullptr;

    if (head_ == nullptr) {
        head_ = newIp;
        tail_ = newIp;
    }else {
        tail_->next = newIp;
        tail_ = newIp;
    }
    return 1;
}

bool IpList::contains(const QString &ip) const {
    auto *curr = head_;
    while (curr != nullptr) {
        if (curr->ip == ip) {
            return true;
        }
        curr = curr->next;
    }
    return false;
}

bool IpList::remove(const QString &ip) {
    auto prev = head_;
    if (prev == nullptr) {
        return false;
    }

    if (prev->ip == ip) {
        head_ = head_->next;
        if (head_ == nullptr) {
            tail_ = nullptr;
        }
        delete prev;
        return true;
    }

    auto curr = head_->next;
    while (curr !=nullptr) {
        if (curr->ip == ip) {
            if (curr == tail_) {
                tail_ = prev;
            }
            prev->next = curr->next;
            delete curr;
            curr = nullptr;
            return true;
        }
        prev = prev->next;
        curr = curr->next;
    }

    return false;
}

bool IpList::loadFromFile(const QString &path) {
    std::ifstream file(path.toStdString());
    if (!file.is_open()) {
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }
        increment(QString::fromStdString(line).trimmed());
    }

    return file.is_open();
}

bool IpList::saveToFile(const QString &path) {
    std::ofstream file(path.toStdString(), std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }
    auto tmp = head_;
    while (tmp!=nullptr) {
        file << tmp->ip.toStdString() << "\n";
        tmp = tmp->next;
    }
    return file.is_open();
}

const IpNode* IpList::head() const {
    return head_;
}
