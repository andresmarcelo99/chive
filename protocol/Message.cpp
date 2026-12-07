//
// Created by Marcelo Garcia on 11/21/26.
//

#include "Message.h"
#include <QStringList>
#include <climits>

// Nombre de cada tipo en la trama, en el mismo orden que el enum MsgType
static const QString TYPE_NAMES[] = {"TEL", "HB", "PONG", "AUTH", "ATK", "CMD", "MSG"};
static constexpr int TYPE_COUNT = 7;

Message::Message(MsgType type, const QString &idNode, int cpu, int ram, int latency,
                 const QString &payload)
    : idNode_(idNode), payload_(payload), type_(type),
      cpu_(cpu), ram_(ram), latency_(latency) {}

//TIPO|ID_NODO|CPU|RAM|LATENCIA|PAYLOAD|CHECKSUM\n
QString Message::serialize() const {
    QString s = QStringList{msgTypeToString(type_), idNode_, QString::number(cpu_), QString::number(ram_),
                            QString::number(latency_), payload_}.join('|');
    return s + "|" + QString::number(checksum(s)) + "\n";
}

bool Message::parse(const QString &line, Message &out, QString &error) {
    if (line.isEmpty()) {
        error = "empty message";
        return false;
    }
    QStringList parts = line.split("|");
    if (parts.size() != 7) {
        error = "7 fields were expected, received: " + QString::number(parts.size());
        return false;
    }
    MsgType type;
    if (!msgTypeFromString(parts[0], type)) {
        error = "unknown type: " + parts[0];
        return false;
    }

    const QString &id = parts[1];
    if (id.isEmpty() || id.length()>32) {
        error = "ID_NODE with invalid length";
        return false;
    }

    for (QChar c : id) {
        if (!c.isLetterOrNumber() && c!='-') {
            error = "ID_NODE with invalid character: " + QString(c);
            return false;
        }
    }

    int cpu, ram, latency, received;
    if (!readInt(parts[2], "CPU", 0, 100, cpu, error)) return false;
    if (!readInt(parts[3], "RAM", 0, 100, ram, error)) return false;
    if (!readInt(parts[4], "LATENCY", 0, INT_MAX, latency, error)) return false;
    if (!readInt(parts[6], "CHECKSUM", 0, 255, received, error)) return false;

    const QString &payload = parts[5];
    if (payload.isEmpty()) {
        error = "empty PAYLOAD (use '-')";
        return false;
    }

    // El checksum cubre todo lo anterior al último '|'
    QString body = line.left(line.lastIndexOf('|'));
    if (checksum(body) != received) {
        error = "invalid checksum: expected " + QString::number(checksum(body))
                + ", received " + parts[6];
        return false;
    }

    out = Message(type, id, cpu, ram, latency, payload);
    return true;
}

int Message::checksum(const QString &text) {
    int result = 0;
    for (char b : text.toUtf8())
        result ^= static_cast<unsigned char>(b);   // XOR conversion
    return result;
}

// Convierte el texto a int y revisa que este en [min, max]
bool Message::readInt(const QString &field, const QString &name, int min, int max, int &out, QString &error) {
    bool ok = false;
    out = field.toInt(&ok);
    if (!ok) {
        error = name + " is not an int";
        return false;
    }
    if (out < min || out > max) {
        error = name + " out of range: " + field;
        return false;
    }
    return true;
}

QString Message::msgTypeToString(MsgType t) {
    return TYPE_NAMES[static_cast<int>(t)];
}

bool Message::msgTypeFromString(const QString &t, MsgType &out) {
    for (int i = 0; i < TYPE_COUNT; i++) {
        if (t == TYPE_NAMES[i]) {
            out = static_cast<MsgType>(i);
            return true;
        }
    }
    return false;
}
