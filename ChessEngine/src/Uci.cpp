#include "Uci.h"

#include <iostream>
#include <sstream>

#include "search.h"

void Uci::loop()
{
    std::string line;
    while (std::getline(std::cin, line))
    {
        if (!line.empty())
        {
            handle_line(line);
        }
    }
}

void Uci::handle_line(const std::string& line)
{
    if (line == "uci")
    {
        cmd_uci();
    }
    else if (line == "isready")
    {
        cmd_isready();
    }
    else if (line.rfind("position", 0) == 0)
    {
        cmd_position(line);
    }
    else if (line == "ucinewgame")
    {
        cmd_ucinewgame();
    }
    else if (line.rfind("go", 0) == 0)
    {
        cmd_go(line);
    }
    else if (line == "stop")
    {
        // todo: stop search here
    }
    else if (line == "quit")
    {
        std::exit(0);
    }
    else if (line == "d")
    {
        _pos.print();
    }
    else if (line == "eval")
    {
        int s = _pos.evaluate_material();
        std::cout << "info string eval (material) " << s << std::endl;
    }
    else
    {
        // unknown command, ignore
    }
}

void Uci::cmd_uci()
{
    // identify
    std::cout << "id name ChessEngine 0.1" << std::endl;
    std::cout << "id author Sven Erik Moss Wilhelmsen & GPT-5 Thinking" << std::endl;

    // optional options we support later
    //std::cout << "option name Hash type spin default 16 min 1 max 1024" << std::endl;

    std::cout << "uciok" << std::endl;
}

void Uci::cmd_isready()
{
    std::cout << "readyok" << std::endl;
}

void Uci::cmd_ucinewgame()
{
    // todo: clear hash, history, etc.
}

void Uci::cmd_position(const std::string& line)
{
    std::istringstream iss(line);
    std::string token;
    iss >> token; // "position"

    iss >> token;
    if (token == "startpos")
    {
        _pos.set_startpos();
    }
    else if (token == "fen")
    {
        // read the rest of the line as fen parts
        std::string fenPart;
        std::string fenString;
        // we need 6 fields; simplest is to read 6 tokens and join with space
        std::string f[6];
        for (int i = 0; i < 6 && (iss >> f[i]); ++i) { }

        fenString = f[0];
        for (int i = 1; i < 6; ++i)
        {
            if (!f[i].empty())
            {
                fenString += " " + f[i];
            }
        }

        _pos.set_fen(fenString);
    }

    // Check if there are moves after that
    std::string mv;
    while (iss >> mv)
    {
        if (mv == "moves")
        {
            continue;
        }

        _pos.make_uci_move(mv);
    }
}

void Uci::cmd_go(const std::string& line)
{
    std::vector<std::string> moves;
    _pos.generate_legal_moves(moves);

    if (moves.empty())
    {
        std::cout << "bestmove 0000\n";
        return;
    }

    Color stm = _pos.side_to_move();
    std::string bestMove = moves[0];
    int bestScore = (stm == WHITE) ? -999999 : 999999;

    int depth = 2; // or 1 to start

    for (const auto &m : moves)
    {
        Position child = _pos.make_copy_and_move(m);
        int score = search(child, depth - 1);

        if (stm == WHITE)
        {
            if (score > bestScore)
            {
                bestScore = score;
                bestMove = m;
            }
        }
        else
        {
            if (score < bestScore)
            {
                bestScore = score;
                bestMove = m;
            }
        }
    }

    std::cout << "bestmove " << bestMove << "\n";
}
