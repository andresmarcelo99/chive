//
// Created by Marcelo Garcia on 11/20/26.
//

#ifndef CHIVE_AGENTVIEW_H
#define CHIVE_AGENTVIEW_H

#include <ftxui/ftxui.hpp>
#include <ftxui/component/loop.hpp>
#include <QTimer>
#include "ClientAgent.h"

class AgentView {
public:
    explicit AgentView(ClientAgent &client);
    int runAgentClient();
private:
    void displayAgentClient();
    ftxui::Element header();
    ftxui::Element sent();
    ClientAgent& agent_;
};


#endif //CHIVE_AGENTVIEW_H
