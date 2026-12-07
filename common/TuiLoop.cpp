//
// Created by Marcelo Garcia on 12/7/26.
//

#include "TuiLoop.h"
#include <ftxui/component/loop.hpp>
#include <QCoreApplication>
#include <QTimer>

int runTui(ftxui::ScreenInteractive &screen, ftxui::Component view) {
    ftxui::Loop loop(&screen, std::move(view));
    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, [&] {
        loop.RunOnce();
        if (loop.HasQuitted()) {
            QCoreApplication::quit();
        }
    });
    timer.start(16);
    return QCoreApplication::exec();
}
