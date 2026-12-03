//
// Created by Marcelo Garcia on 11/30/26.
//

#include "TelemetryMatrix.h"
#include <QMutexLocker>

TelemetryMatrix::TelemetryMatrix(int rows, int cols) {
    if (rows < 1 ) {
        rows = 1;
    }
    if (cols < 1) {
        cols = 1;
    }
    allocate(rows, cols);
}

TelemetryMatrix::~TelemetryMatrix() {
    release();
}

bool TelemetryMatrix::updateNode(const QString &id, const NodeMetric &sample) {
    QMutexLocker locker(&mutex_);
    if (id.isEmpty()) return false;

    int r = findRow(id);
    if (r == -1) {
        r = findRow("");
        if (r == -1) {
            grow(rows_ * 2);
            r = findRow("");
        }
        ids_[r]=id;
        next_[r]=0;
    }
    table_[r][next_[r]] = sample;
    next_[r] = (next_[r] + 1) % cols_;
    return true;
}

bool TelemetryMatrix::findById(const QString &id, NodeMetric &out) const {
    QMutexLocker locker(&mutex_);
    int r = findRow(id);
    if (r == -1 || id.isEmpty()) return false;
    int latest = (next_[r] - 1 + cols_) % cols_;
    out = table_[r][latest];
    return true;
}

bool TelemetryMatrix::clearRow(const QString &id) {
    QMutexLocker locker(&mutex_);
    int r = findRow(id);
    if (r == -1) return false;
    ids_[r] = "";
    next_[r] = 0;
    for (int c = 0; c < cols_; c++) {
        table_[r][c] = NodeMetric();
    }
    return true;
}

bool TelemetryMatrix::resize(int newRows) {
    QMutexLocker locker(&mutex_);
    grow(newRows);
    return true;
}

void TelemetryMatrix::reset() {
    QMutexLocker locker(&mutex_);
    int tmpR = rows_;
    int tmpC = cols_;
    release();
    allocate(tmpR, tmpC);
}

bool TelemetryMatrix::grow(int newRows) {
    if (newRows <= rows_) return false;

    NodeMetric **t = new NodeMetric*[newRows];
    QString *ids = new QString[newRows];
    int *next = new int[newRows]();

    for (int r = 0; r < rows_; ++r) {
        t[r] = table_[r];
        ids[r]= ids_[r];
        next[r] = next_[r];
    }

    for (int r = rows_; r < newRows; r++) {
        t[r] = new NodeMetric[cols_];
    }

    delete[] table_;
    delete[] ids_;
    delete[] next_;

    table_ = t;
    ids_ = ids;
    next_ = next;
    rows_ = newRows;
    return true;
}

int TelemetryMatrix::findRow(const QString &id) const {
    for (int r = 0; r < rows_; r++) {
        if (ids_[r]==id) return r;
    }
    return -1;
}

void TelemetryMatrix::release() {
    for (int r = 0; r < rows_; r++) {
        delete[] table_[r];
    }
    delete[] table_;
    delete[] ids_;
    delete[] next_;
    table_ = nullptr; ids_ = nullptr; next_ = nullptr;
    rows_ = 0; cols_ = 0;
}

void TelemetryMatrix::allocate(int rows, int cols) {
    table_ = new NodeMetric*[rows];
    ids_ = new QString[rows];
    next_ = new int[rows]();
    for (int r = 0; r < rows; r++) {
        table_[r] = new NodeMetric[cols];
    }
    rows_ = rows;
    cols_ = cols;
}

