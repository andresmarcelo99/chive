//
// Created by Marcelo Garcia on 11/30/26.
//

#include "TelemetryMatrix.h"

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
    //clear();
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

