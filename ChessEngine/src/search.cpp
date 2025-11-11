#include "search.h"

#include <algorithm>

int search(Position& pos, int depth)
{
    if (depth == 0)
    {
        return pos.evaluate_material();
    }

    std::vector<std::string> moves;
    pos.generate_legal_moves(moves);
    Color stm = pos.side_to_move();

    if (moves.empty())
    {
        return pos.evaluate_material();
    }
    
    int best;

    if (stm == WHITE)
    {
        best = -999999;
        for (const auto& m : moves)
        {
            Position child = pos.make_copy_and_move(m);
            int score = search(child, depth - 1);
            best = std::max(score, best);
        }
    }
    else
    {
        best = 999999;
        for (const auto& m : moves)
        {
            Position child = pos.make_copy_and_move(m);
            int score = search(child, depth - 1);
            best = std::min(score, best);
        }
    }
    
    return best;
}