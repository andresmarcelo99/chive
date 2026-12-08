//
// Created by Marcelo Garcia on 12/7/26.
//

#ifndef CHIVE_CONFIG_H
#define CHIVE_CONFIG_H
#include <QString>
#include "Types.h"
#include <fstream>

// Todos los numeros configurables del programa en un solo lugar.
// Los valores de aqui son los de por defecto; load() los reemplaza con los de chive.conf (#12)
class Config {
public:
    bool load(const QString &path);
    bool save(const QString &path) const;

    quint16 tcpPort = 8080;
    quint16 udpPort = 8081;
    QString authKey = "chive2026";
    SecurityLevel level = SecurityLevel::LEVEL1;

    // Heartbeat (nivel 1)
    int hbIntervalMs = 2000;
    int hbTimeoutMs = 6000;

    // Umbrales del motor de reglas (nivel 2)
    int maxLatencyMs = 200;
    int maxPacketsPerSec = 15;
    int maxAuthFailures = 3;

    // Archivos (#12)
    QString logPath = "chive.log";
    QString blacklistPath = "blacklist.txt";
private:
    bool hasValidInt(int n);
};


#endif //CHIVE_CONFIG_H
