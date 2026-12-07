//
// Created by Marcelo Garcia on 11/30/26.
//

#ifndef CHIVE_METRICSMATRIX_H
#define CHIVE_METRICSMATRIX_H
#include <QMutex>
#include <QString>
#include "common/Types.h"

struct NodeMetric {
    qint64 latency = 0;
    qint64 packets = 0;
    qint64 cpu = 0;
    qint64 ram = 0;
    NodeStatus status = NodeStatus::ACTIVE;
    SeverityType severity = SeverityType::LOW;
};

class TelemetryMatrix {
public:
    bool updateNode(const QString &id, const NodeMetric &sample);
    bool findById(const QString &id, NodeMetric &out) const;
    bool clearRow(const QString &id);
    bool resize(int newRows);
    void reset();

    TelemetryMatrix(int rows, int cols);
    ~TelemetryMatrix();

    TelemetryMatrix(const TelemetryMatrix&) = delete;
    TelemetryMatrix& operator=(const TelemetryMatrix&) = delete;

private:
    bool grow(int newRows);
    int findRow(const QString &id) const;
    void allocate(int rows, int cols);
    void release();
    NodeMetric **table_ = nullptr;
    int rows_ = 0;
    int cols_ = 0;
    QString *ids_ = nullptr;
    int *next_ = nullptr;
    mutable QMutex mutex_;



};


#endif //CHIVE_METRICSMATRIX_H
