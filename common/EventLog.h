//
// Created by Marcelo Garcia on 12/7/26.
//

#ifndef CHIVE_EVENTLOG_H
#define CHIVE_EVENTLOG_H
#include <QString>

// Bitacora de eventos. Guarda las ultimas LOG_SIZE lineas en un arreglo circular
// para la consola de la vista, y (#12) las agrega al archivo de auditoria.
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
    // TODO (#12): std::ofstream file_; abierto con std::ios::app
};


#endif //CHIVE_EVENTLOG_H
