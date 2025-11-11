#pragma once

#include <string>
#include "Position.h"

class Uci
{
public:
    void loop();

private:

    Position _pos;
    
    void handle_line(const std::string& line);
    void cmd_uci();
    void cmd_isready();
    void cmd_ucinewgame();
    void cmd_position(const std::string& line);
    void cmd_go(const std::string& line);
};
