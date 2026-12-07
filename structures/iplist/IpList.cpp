//
// Created by Marcelo Garcia on 12/7/26.
//

#include "IpList.h"

IpList::~IpList() {
    // TODO: liberar todos los nodos (igual que ~ClientList)
}

int IpList::increment(const QString &ip) {
    // TODO: buscar la IP. Si existe, count++. Si no, insertar al final con count = 1.
    // Devolver el conteo nuevo
    Q_UNUSED(ip);
    return 0;
}

bool IpList::contains(const QString &ip) const {
    // TODO: recorrer la lista como ClientList::findById
    Q_UNUSED(ip);
    return false;
}

bool IpList::remove(const QString &ip) {
    // TODO: igual que ClientList::remove, comparando ip (cuidar head_ y tail_)
    Q_UNUSED(ip);
    return false;
}

const IpNode* IpList::head() const {
    return head_;
}
