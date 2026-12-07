//
// Created by Marcelo Garcia on 11/20/26.
//

#ifndef CHIVE_AGENTVIEW_H
#define CHIVE_AGENTVIEW_H

#include <ftxui/ftxui.hpp>
#include "ClientAgent.h"

class AgentView {
public:
    explicit AgentView(ClientAgent &client);
    int run();
private:
    ftxui::Element header();
    ftxui::Element sent();
    ClientAgent& agent_;
};


#endif //CHIVE_AGENTVIEW_H
