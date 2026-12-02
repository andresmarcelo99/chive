//
// Created by Marcelo Garcia on 11/30/26.
//

#ifndef CHIVE_METRICSMATRIX_H
#define CHIVE_METRICSMATRIX_H
#include "NodeMetric.h"
#include <QMutex>

class TelemetryMatrix {
public:
    bool updateNode(QString ids, const NodeMetric &sample);
    bool findById(QString ids, NodeMetric &out);
    bool clearRow(QString ids);
    bool resize(int newRows);
    void reset();

    TelemetryMatrix(int rows, int cols);
    ~TelemetryMatrix();

    TelemetryMatrix(const TelemetryMatrix&) = delete;
    TelemetryMatrix& operator=(const TelemetryMatrix&) = delete;

private:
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
