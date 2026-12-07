//
// Created by Marcelo Garcia on 12/7/26.
//

#include "EventLog.h"
#include <QDateTime>

void EventLog::add(const QString &text) {
    QString time = QDateTime::currentDateTime().toString("HH:mm:ss");
    lines_[next_] = time + " " + text;
    next_ = (next_ + 1) % LOG_SIZE;
    if (count_ < LOG_SIZE) {
        count_++;
    }
    // TODO (#12): si el archivo esta abierto, escribir la linea con fecha completa
    // (QDateTime "yyyy-MM-dd HH:mm:ss") y hacer flush
}

int EventLog::count() const {
    return count_;
}

QString EventLog::line(int i) const {
    int oldest = (next_ - count_ + LOG_SIZE) % LOG_SIZE;
    return lines_[(oldest + i) % LOG_SIZE];
}

bool EventLog::openFile(const QString &path) {
    // TODO (#12): abrir file_ en modo std::ios::app para no borrar los logs anteriores
    Q_UNUSED(path);
    return false;
}
