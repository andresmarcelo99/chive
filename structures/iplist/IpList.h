//
// Created by Marcelo Garcia on 12/7/26.
//

#ifndef CHIVE_IPLIST_H
#define CHIVE_IPLIST_H
#include <QString>

struct IpNode {
    QString ip;
    int count = 0;
    IpNode *next = nullptr;
};

// Lista enlazada de IPs con un contador.
// Se usa para los AUTH fallidos por IP y (#12) para la lista negra.
class IpList {
public:
    IpList() = default;
    ~IpList();

    IpList(const IpList&) = delete;
    IpList& operator=(const IpList&) = delete;

    int increment(const QString &ip);   // suma 1 (crea el nodo si no existe), devuelve el nuevo conteo
    bool contains(const QString &ip) const;
    bool remove(const QString &ip);
    const IpNode* head() const;

private:
    IpNode *head_ = nullptr;
    IpNode *tail_ = nullptr;
};


#endif //CHIVE_IPLIST_H
