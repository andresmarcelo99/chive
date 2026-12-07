//
// Created by Marcelo Garcia on 11/21/26.
//

#ifndef CHIVE_MESSAGE_H
#define CHIVE_MESSAGE_H
#include <QString>


class Message {
public:
    enum class MsgType {
        TEL, HB, PONG, AUTH, ATK, CMD, MSG
    };

    Message() = default;
    Message(MsgType type, const QString &idNode, int cpu, int ram, int latency,
            const QString &payload);

    QString serialize() const;
    static bool parse(const QString &line, Message &out, QString &error);

    QString getIdNode() const {return this->idNode_;}
    QString getPayload() const {return this->payload_;}
    MsgType getMsgType() const {return this->type_;}
    static QString msgTypeToString(MsgType t);
    int getCpu() const {return this->cpu_;}
    int getRam() const {return this->ram_;}
    int getLatency() const {return this->latency_;}

private:
    static bool msgTypeFromString(const QString &t, MsgType &out);
    static bool readInt(const QString &field, const QString &name, int min, int max, int &out, QString &error);
    static int checksum(const QString &text);

    QString idNode_;
    QString payload_;
    MsgType type_ = MsgType::TEL;
    int cpu_ = 0;
    int ram_ = 0;
    int latency_ = 0;

};


#endif //CHIVE_MESSAGE_H
