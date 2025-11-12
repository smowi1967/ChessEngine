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

int search_ab(Position& pos, int depth, int alpha, int beta)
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

    if (stm == WHITE)
    {
        int best = -999999;
        for (const auto& m : moves)
        {
            Position child = pos.make_copy_and_move(m);
            int score = search_ab(child, depth - 1, alpha, beta);
            best = std::max(score, best);
            alpha = std::max(best, alpha);
            if (alpha >= beta)
            {
                break;
            }
        }

        return best;
    }
    else
    {
        int best = 999999;
        for (const auto& m : moves)
        {
            Position child = pos.make_copy_and_move(m);
            int score = search_ab(child, depth - 1, alpha, beta);
            if (score < best)
            {
                best = score;
            }
            if (best < beta)
            {
                beta = best;
            }
            if (alpha >= beta)
            {
                break;  // alpha cutoff
            }
        }

        return best;
    }
}