//
// Created by Marcelo Garcia on 11/30/26.
//

#ifndef CHIVE_NODEMETRICS_H
#define CHIVE_NODEMETRICS_H
#include "structures/linkedlist/NodeData.h"
#include "structures/stack/AlertData.h"

struct NodeMetric {
    qint64 latency = 0;
    qint64 packets = 0;
    qint64 cpu = 0;
    qint64 ram = 0;
    NodeStatus status = NodeStatus::ACTIVE;
    SeverityType severity = SeverityType::LOW;

};


#endif //CHIVE_NODEMETRICS_H
