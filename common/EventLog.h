//
// Created by Marcelo Garcia on 12/7/26.
//

#ifndef CHIVE_EVENTLOG_H
#define CHIVE_EVENTLOG_H
#include <fstream>
#include <QString>

class EventLog {
public:
    static constexpr int LOG_SIZE = 50;

    void add(const QString &text);
    int count() const;
    QString line(int i) const;   // 0 = la mas vieja

    bool openFile(const QString &path);

private:
    QString lines_[LOG_SIZE];
    int next_ = 0;
    int count_ = 0;
    std::ofstream file_;
};


#endif //CHIVE_EVENTLOG_H
