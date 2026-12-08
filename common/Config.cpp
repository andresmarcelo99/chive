//
// Created by Marcelo Garcia on 12/7/26.
//

#include "Config.h"


bool Config::load(const QString &path) {
    std::ifstream file(path.toStdString());
    if (!file.is_open()) {
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        size_t pos = line.find("=");
        if (pos == std::string::npos) {
            continue; // linea dañada
        }
        QString key = QString::fromStdString(line.substr(0, pos)).trimmed();
        QString value = QString::fromStdString(line.substr(pos + 1)).trimmed();
        bool ok = false;
        int n = value.toInt(&ok);
        if (key == "tcpPort" && ok && hasValidInt(n)) {
            tcpPort = n;
        }
        if (key == "udpPort" && ok && hasValidInt(n)) {
            udpPort = n;
        }
        if (key == "level" && ok && hasValidInt(n) && n >= 1 && n <= 3) {
            level = static_cast<SecurityLevel>(n);
        }
        if (key == "hbIntervalMs" && ok && hasValidInt(n)) {
            hbIntervalMs = n;
        }
        if (key == "hbTimeoutMs" && ok && hasValidInt(n)) {
            hbTimeoutMs = n;
        }
        if (key == "maxLatencyMs" && ok && hasValidInt(n)) {
            maxLatencyMs = n;
        }
        if (key == "maxPacketsPerSec" && ok && hasValidInt(n)) {
            maxPacketsPerSec = n;
        }
        if (key == "maxAuthFailures" && ok && hasValidInt(n)) {
            maxAuthFailures = n;
        }

        if (key == "authKey") {
            authKey = value;
        }
        if (key == "logPath") {
            logPath = value;
        }
        if (key == "blacklistPath") {
            blacklistPath= value;
        }
    }

    return true;
}

bool Config::hasValidInt(int n) {
    if (n>=1 && n<= 65535) {
        return true;
    }
    return false;
}

bool Config::save(const QString &path) const {
    std::ofstream file(path.toStdString(), std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }
    file << "# chive.conf\n";
    file << "tcpPort=" << tcpPort << "\n";
    file << "udpPort=" << udpPort << "\n";
    file << "authKey=" << authKey.toStdString() << "\n";
    file << "level=" << static_cast<int>(level) << "\n";
    file << "hbIntervalMs=" << hbIntervalMs << "\n";
    file << "hbTimeoutMs=" << hbTimeoutMs << "\n";
    file << "maxLatencyMs=" << maxLatencyMs << "\n";
    file << "maxPacketsPerSec=" << maxPacketsPerSec << "\n";
    file << "maxAuthFailures=" << maxAuthFailures << "\n";
    file << "logPath=" << logPath.toStdString() << "\n";
    file << "blacklistPath=" << blacklistPath.toStdString() << "\n";

    return file.is_open();
}
