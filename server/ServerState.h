//
// Created by Marcelo Garcia on 12/7/26.
//

#ifndef CHIVE_SERVERSTATE_H
#define CHIVE_SERVERSTATE_H
#include "common/EventLog.h"
#include "structures/iplist/IpList.h"
#include "structures/linkedlist/ClientList.h"
#include "structures/matrix/TelemetryMatrix.h"
#include "structures/queue/PacketQueue.h"
#include "structures/stack/AlertStack.h"

// Todos los datos del servidor. Es de IdsServer; RuleEngine los modifica y ServerView los lee.
// Solo queue se usa desde otros hilos (los SocketWorker), lo demas vive en el hilo principal.
struct ServerState {
    EventLog log;
    ClientList clients;
    AlertStack alerts;
    TelemetryMatrix matrix{16, 30};   // 16 nodos y 30 muestras
    IpList authFailures;
    IpList blacklist;
    PacketQueue queue;
};

#endif //CHIVE_SERVERSTATE_H
