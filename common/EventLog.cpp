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
    if (file_.is_open()) {
        QString date = QDateTime::currentDateTime().toString();
        file_ << (date + " " + text).toStdString() << "\n";
        file_.flush();
    }
}

int EventLog::count() const {
    return count_;
}

QString EventLog::line(int i) const {
    int oldest = (next_ - count_ + LOG_SIZE) % LOG_SIZE;
    return lines_[(oldest + i) % LOG_SIZE];
}

bool EventLog::openFile(const QString &path) {
    file_.open(path.toStdString(), std::ios::app);
    return file_.is_open();
}
