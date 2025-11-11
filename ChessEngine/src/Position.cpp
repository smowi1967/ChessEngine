#include "Position.h"

#include <sstream>
#include <iostream>
#include <ostream>

static inline std::string square_to_uci(int sq)
{
    char f = 'a' + (sq % 8);
    char r = '1' + (sq / 8);
    return { f, r };
}

static inline void add_move(std::vector<std::string>& out, int from, int to)
{
    std::string m;
    m.reserve(4);
    m += 'a' + (from % 8);
    m += '1' + (from / 8);
    m += 'a' + (to % 8);
    m += '1' + (to / 8);
    out.push_back(std::move(m));
}

static Bitboard occupied_all(const Position& p)
{
    Bitboard occ = 0;
    for (int c = 0; c < COLOR_NB; ++c)
    {
        for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
        {
            occ |= p.pieces(static_cast<Color>(c), static_cast<PieceType>(pt));
        }
    }
    return occ;
}

/**
 * 
 */
Position::Position()
{
    set_startpos();
}

void Position::set_startpos()
{
    // Clear all
    for (int c = 0; c < COLOR_NB; ++c)
    {
        for (int p = 0; p < PIECE_TYPE_NB; ++p)
        {
            _bb[c][p] = 0ULL;
        }
    }

    // White pawns on rank 2
    _bb[WHITE][PAWN]    = 0x000000000000FF00ULL;
    // White pieces on rank 1
    _bb[WHITE][ROOK]    = 0x0000000000000081ULL;
    _bb[WHITE][KNIGHT]  = 0x0000000000000042ULL;
    _bb[WHITE][BISHOP]  = 0x0000000000000024ULL;
    _bb[WHITE][QUEEN]   = 0x0000000000000008ULL;
    _bb[WHITE][KING]    = 0x0000000000000010ULL;

    // Black pawns on rank 7
    _bb[BLACK][PAWN]    = 0x00FF000000000000ULL;
    // Black pieces on rank 8
    _bb[BLACK][ROOK]    = 0x8100000000000000ULL;
    _bb[BLACK][KNIGHT]  = 0x4200000000000000ULL;
    _bb[BLACK][BISHOP]  = 0x2400000000000000ULL;
    _bb[BLACK][QUEEN]   = 0x0800000000000000ULL;
    _bb[BLACK][KING]    = 0x1000000000000000ULL;

    _sideToMove = WHITE;
}

/**
 * 
 */
void Position::set_fen(const std::string& fen)
{
    // Clear everything
    for (int c = 0; c < COLOR_NB; ++c)
    {
        for (int p = 0; p < PIECE_TYPE_NB; ++p)
        {
            _bb[c][p] = 0ULL;
        }
    }

    _castlingRights = 0;
    _epSquare = -1;
    _halfmoveClock = 0;
    _fullmoveNumber = 1;

    std::istringstream iss(fen);
    std::string placement, stm, castling, ep, halfmv, fullmv;
    iss >> placement >> stm >> castling >> ep >> halfmv >> fullmv;

    // 1) piece placement
    // ranks are separated by '/'
    int rank = 7;
    int file = 0;

    for (char ch : placement)
    {
        if (ch == '/')
        {
            rank -= 1;
            file = 0;
        }
        else if (std::isdigit(static_cast<unsigned char>(ch)))
        {
            file += ch - '0';
        }
        else
        {
            Color c = std::isupper(static_cast<unsigned char>(ch)) ? WHITE : BLACK;
            char lower = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            PieceType pt;

            if (lower == 'p')
            {
                pt = PAWN;
            }
            else if (lower == 'r')
            {
                pt = ROOK;
            }
            else if (lower == 'n')
            {
                pt = KNIGHT;
            }
            else if (lower == 'b')
            {
                pt = BISHOP;
            }
            else if (lower == 'q')
            {
                pt = QUEEN;
            }
            else // 'k'
            {
                pt = KING;
            }

            int sq = rank * 8 + file;
            _bb[c][pt] |= (1ULL << sq);
            file += 1;
        }
    }

    // 2) side to move
    if (stm == "w")
    {
        _sideToMove = WHITE;
    }
    else if (stm == "b")
    {
        _sideToMove = BLACK;
    }

    // 3) castling
    if (castling != "-")
    {
        for (char c : castling)
        {
            if (c == 'K')
            {
                _castlingRights |= 1;
            }
            else if (c == 'Q')
            {
                _castlingRights |= 2;
            }
            else if (c == 'k')
            {
                _castlingRights |= 4;
            }
            else if (c == 'q')
            {
                _castlingRights |= 8;
            }
        }
    }

    // 4) en passant
    if (ep != "-")
    {
        // like "e3"
        int fileEp = ep[0] - 'a';
        int rankEp = ep[1] - '1';
        _epSquare = rankEp * 8 + fileEp;
    }
    else
    {
        _epSquare = -1;
    }

    // 5) halfmove
    if (!halfmv.empty())
    {
        _halfmoveClock = std::stoi(halfmv);
    }

    // 6) fullmove
    if (!fullmv.empty())
    {
        _fullmoveNumber = std::stoi(fullmv);
    }
}

int Position::evaluate_material() const
{
    // simple material values
    constexpr int vals[PIECE_TYPE_NB] = {
        100,    // pawn
        320,    // knight
        330,    // bishop
        500,    // rook
        900,    // queen
        0       // king
    };

    auto count_bits = [](Bitboard b) -> int
    {
        int c = 0;

        while (b)
        {
            b &= (b - 1);
            c++;
        }
        
        return c;
    };

    int score = 0;

    for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
    {
        int w = count_bits(_bb[WHITE][pt]) * vals[pt];
        int b = count_bits(_bb[BLACK][pt]) * vals[pt];
        score += (w - b);
    }

    return score;
}

int Position::square_from_uci(const std::string& s, int index)
{
    // s[index+0] = file 'a'..'h'
    // s[index+1] = rank '1'..'8'
    int file = s[index+0] - 'a';    // 0..7
    int rank = s[index+1] - '1';    // 0..7
    return square_from_file_rank(file, rank);
}

void Position::clear_square(int sq)
{
    Bitboard mask = ~(1ULL << sq);
    for (int c = 0; c < COLOR_NB; ++c)
    {
        for (int p = 0; p < PIECE_TYPE_NB; ++p)
        {
            _bb[c][p] &= mask;
        }
    }
}

void Position::set_piece(Color c, PieceType pt, int sq)
{
    _bb[c][pt] |= (1ULL << sq);
}

void Position::generate_pseudo_legal_moves(std::vector<std::string>& out) const
{
    out.clear();
    Bitboard occ = occupied_all(*this);
    Color stm = _sideToMove;

    if (stm == WHITE)
    {
        // 1) pawns (white only for now)
        Bitboard pawns = _bb[WHITE][PAWN];
        while (pawns)
        {
            unsigned long idx;
            _BitScanForward64(&idx, pawns);
            pawns &= pawns - 1;
            int from = (int)idx;
            int file = from % 8;

            // single push
            int one = from + 8;
            if (one < 64 && ((occ & (1ULL << one)) == 0))
            {
                add_move(out, from, one);

                // double push from rank 2 (rank == 1)
                if (from / 8 == 1)
                {
                    int two = from + 16;
                    if ((occ & 1ULL << two) == 0)
                    {
                        add_move(out, from, two);
                    }
                }
            }

            // capture left (to = +7)
            if (file > 0)
            {
                int cap = from + 7;
                if (cap < 64)
                {
                    bool hasBlack = false;
                    for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
                    {
                        if (_bb[BLACK][pt] & (1ULL << cap))
                        {
                            hasBlack = true;
                            break;
                        }
                    }
                    if (hasBlack)
                    {
                        add_move(out, from, cap);
                    }
                }
            }

            // capture right (to = +9)
            if (file < 7)
            {
                int cap = from + 9;
                if (cap < 64)
                {
                    bool hasBlack = false;
                    for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
                    {
                        if (_bb[BLACK][pt] & (1ULL << cap))
                        {
                            hasBlack = true;
                            break;
                        }
                    }
                    if (hasBlack)
                    {
                        add_move(out, from, cap);
                    }
                }
            }
        }
    }
    else if (stm == BLACK)
    {
        Bitboard pawns = _bb[BLACK][PAWN];
        while (pawns)
        {
            unsigned long idx;
            _BitScanForward64(&idx, pawns);
            pawns &= pawns - 1;
            int from = (int)idx;
            int file = from % 8;

            // push
            int one = from - 8;
            if (one >= 0 && ((occ & (1ULL << one)) == 0))
            {
                add_move(out, from, one);

                // double push from rank 7 (rank == 6)
                if ((from / 8) == 6)
                {
                    int two = from - 16;
                    if (two >= 0 && (occ & 1ULL << two) == 0)
                    {
                        add_move(out, from, two);
                    }
                }
            }

            // capture to file-1  (from - 9)
            if (file > 0)
            {
                int cap = from - 9;
                if (cap >= 0)
                {
                    bool hasWhite = false;
                    for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
                    {
                        if (_bb[WHITE][pt] & (1ULL << cap))
                        {
                            hasWhite = true;
                            break;
                        }
                    }
                    if (hasWhite)
                    {
                        add_move(out, from, cap);
                    }
                }
            }

            // capture to file+1  (from - 7)
            if (file < 7)
            {
                int cap = from - 7;
                if (cap >= 0)
                {
                    bool hasWhite = false;
                    for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
                    {
                        if (_bb[WHITE][pt] & (1ULL << cap))
                        {
                            hasWhite = true;
                            break;
                        }
                    }
                    if (hasWhite)
                    {
                        add_move(out, from, cap);
                    }
                }
            }
        }
    }
    generate_knight_moves(stm, out);
    generate_rook_moves(stm, out);
    generate_bishop_moves(stm, out);
    generate_queen_moves(stm, out);
    generate_king_moves(stm, out);
}

void Position::generate_legal_moves(std::vector<std::string>& out) const
{
    std::vector<std::string> pseudo;
    generate_pseudo_legal_moves(pseudo);

    out.clear();

    Color mover = _sideToMove;
    Color opp   = (mover == WHITE) ? BLACK : WHITE;

    for (const auto& m : pseudo)
    {
        Position after = this->make_copy_and_move(m);

        // after the move, it's opp's turn, but we need to check
        // whether the mover's king is now attacked by opp
        int kingSq = after.find_king(mover);
        if (kingSq == -1)
        {
            continue; // malformed, skip
        }

        if (!after.is_square_attacked(kingSq, opp))
        {
            out.push_back(m);
        }
    }
}

void Position::generate_knight_moves(Color c, std::vector<std::string>& out) const
{
    static const int knightDeltas[8] = { 17, 15, 10, 6, -6, -10, -15, -17 };
    Bitboard knights = _bb[c][KNIGHT];

    while (knights)
    {
        unsigned long idx;
        _BitScanForward64(&idx, knights);
        knights &= knights - 1;
        int from = static_cast<int>(idx);
        int fromFile = from % 8;
        int fromRank = from / 8;

        for (int d : knightDeltas)
        {
            int to = from + d;
            if (to < 0 || to >= 64) continue;

            int toFile = to % 8;
            int toRank = to / 8;
            if (std::abs(toFile - fromFile) > 2 || std::abs(toRank - fromRank) > 2) continue;
            bool own = false;
            for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
            {
                if (_bb[c][pt] & (1ULL << to))
                {
                    own = true;
                    break;
                }
            }
            if (own) continue;

            add_move(out, from, to);
        }
    }
}

void Position::generate_rook_moves(Color c, std::vector<std::string>& out) const
{
    Bitboard rooks = _bb[c][ROOK];

    // build occupied once
    Bitboard occ = 0;
    for (int cc = 0; cc < COLOR_NB; ++cc)
    {
        for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
        {
            occ |= _bb[cc][pt];
        }
    }

    while (rooks)
    {
        unsigned long idx;
        _BitScanForward64(&idx, rooks);
        rooks &= rooks - 1;
        int from = static_cast<int>(idx);
        int fromFile = from % 8;
        int fromRank = from / 8;

        // 4 directions: +8 (north), -8 (south), +1 (east), -1 (west)
        // north
        for (int r = fromRank + 1; r < 8; ++r)
        {
            int to = r * 8 + fromFile;
            Bitboard mask = 1ULL << to;
            // own piece? stop
            bool own = false;
            for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
            {
                if (_bb[c][pt] & mask)
                {
                    own = true;
                    break;
                }
            }
            if (own) break;

            add_move(out, from, to);

            // enemy piece? add move then stop
            bool enemy = false;
            Color opp = (c == WHITE) ? BLACK : WHITE;
            for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
            {
                if (_bb[opp][pt] & mask)
                {
                    enemy = true;
                    break;
                }
            }
            if (enemy) break;
        }

        // south
        for (int r = fromRank - 1; r >= 0; --r)
        {
            int to = r * 8 + fromFile;
            Bitboard mask = 1ULL << to;
            bool own = false;
            for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
            {
                if (_bb[c][pt] & mask)
                {
                    own = true;
                    break;
                }
            }
            if (own) break;

            add_move(out, from, to);

            bool enemy = false;
            Color opp = (c == WHITE) ? BLACK : WHITE;
            for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
            {
                if (_bb[opp][pt] & mask)
                {
                    enemy = true;
                    break;
                }
            }
            if (enemy) break;
        }

        // east (file + 1)
        for (int f = fromFile + 1; f < 8; ++f)
        {
            int to = fromRank * 8 + f;
            Bitboard mask = 1ULL << to;

            bool own = false;
            for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
            {
                if (_bb[c][pt] & mask)
                {
                    own = true;
                    break;
                }
            }
            if (own) break;

            add_move(out, from, to);

            bool enemy = false;
            Color opp = (c == WHITE) ? BLACK : WHITE;
            for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
            {
                if (_bb[opp][pt] & mask)
                {
                    enemy = true;
                    break;
                }
            }
            if (enemy) break;
        }

        // west (file - 1)
        for (int f = fromFile - 1; f >= 0; --f)
        {
            int to = fromRank * 8 + f;
            Bitboard mask = 1ULL << to;

            bool own = false;
            for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
            {
                if (_bb[c][pt] & mask)
                {
                    own = true;
                    break;
                }
            }
            if (own) break;

            add_move(out, from, to);

            bool enemy = false;
            Color opp = (c == WHITE) ? BLACK : WHITE;
            for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
            {
                if (_bb[opp][pt] & mask)
                {
                    enemy = true;
                    break;
                }
            }
            if (enemy) break;
        }
    }
}

void Position::generate_bishop_moves(Color c, std::vector<std::string>& out) const
{
    Bitboard bishops = _bb[c][BISHOP];
    Color opp = (c == WHITE) ? BLACK : WHITE;

    while (bishops)
    {
        unsigned long idx;
        _BitScanForward64(&idx, bishops);
        bishops &= bishops - 1;
        int from = static_cast<int>(idx);
        int fromFile = from % 8;
        int fromRank = from / 8;

        // 4 diagonal directions: NE (+9), NW (+7), SE (-7), SW (-9)
        const int deltas[4] = { 9, 7, -7, -9 };

        for (int d : deltas)
        {
            int to = from;

            while (true)
            {
                int toFile = to % 8;
                int toRank = to / 8;
                to += d;

                if (to < 0 || to >= 64)
                {
                    break;
                }

                int newFile = to % 8;
                int newRank = to / 8;

                // stop if it wraps around the board (e.g., a1 → h2)
                if (std::abs(newFile - toFile) != 1 || std::abs(newRank - toRank) != 1)
                {
                    break;
                }

                Bitboard mask = 1ULL << to;

                // own piece → stop
                bool own = false;
                for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
                {
                    if (_bb[c][pt] & mask)
                    {
                        own = true;
                        break;
                    }
                }
                if (own)
                {
                    break;
                }

                add_move(out, from, to);

                // enemy piece → add move and stop
                bool enemy = false;
                for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
                {
                    if (_bb[opp][pt] & mask)
                    {
                        enemy = true;
                        break;
                    }
                }
                if (enemy)
                {
                    break;
                }
            }
        }
    }
}

void Position::generate_queen_moves(Color c, std::vector<std::string>& out) const
{
    Bitboard queens = _bb[c][QUEEN];
    Color opp = (c == WHITE) ? BLACK : WHITE;

    while (queens)
    {
        unsigned long idx;
        _BitScanForward64(&idx, queens);
        queens &= queens - 1;
        int from = static_cast<int>(idx);
        int fromFile = from % 8;
        int fromRank = from / 8;

        // 8 directions: rook (4) + bishop (4)
        const int deltas[8] = { 8, -8, 1, -1, 9, 7, -7, -9 };

        for (int d : deltas)
        {
            int to = from;
            while (true)
            {
                int prevFile = to % 8;
                int prevRank = to / 8;

                to += d;
                if (to < 0 || to >= 64)
                {
                    break;
                }

                int newFile = to % 8;
                int newRank = to / 8;

                // stop if we wrapped (important for +/-1 and diagonals)
                if (std::abs(newFile - prevFile) > 1 || std::abs(newRank - prevRank) > 1)
                {
                    break;
                }

                Bitboard mask = 1ULL << to;

                // own piece → stop
                bool own = false;
                for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
                {
                    if (_bb[c][pt] & mask)
                    {
                        own = true;
                        break;
                    }
                }
                if (own)
                {
                    break;
                }

                add_move(out, from, to);

                // enemy piece → add and stop
                bool enemy = false;
                for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
                {
                    if (_bb[opp][pt] & mask)
                    {
                        enemy = true;
                        break;
                    }
                }
                if (enemy)
                {
                    break;
                }
            }
        }
    }
}

void Position::generate_king_moves(Color c, std::vector<std::string>& out) const
{
    Bitboard king = _bb[c][KING];
    if (!king)
    {
        return;
    }

    unsigned long idx;
    _BitScanForward64(&idx, king);
    int from = static_cast<int>(idx);
    int fromFile = from % 8;
    int fromRank = from / 8;

    Color opp = (c == WHITE) ? BLACK : WHITE;

    const int deltas[8] = { 8, -8, 1, -1, 9, 7, -7, -9 };

    for (int d : deltas)
    {
        int to = from + d;
        if (to < 0 || to >= 64)
        {
            continue;
        }

        int toFile = to % 8;
        int toRank = to / 8;

        // make sure we didn’t wrap (e.g. from h-file to a-file)
        if (std::abs(toFile - fromFile) > 1 || std::abs(toRank - fromRank) > 1)
        {
            continue;
        }

        Bitboard mask = 1ULL << to;

        // can't land on own piece
        bool own = false;
        for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
        {
            if (_bb[c][pt] & mask)
            {
                own = true;
                break;
            }
        }
        if (own)
        {
            continue;
        }

        add_move(out, from, to);
        // if it’s an enemy, we already added it, king stops there anyway
    }
}

int Position::find_king(Color c) const
{
    Bitboard king = _bb[c][KING];

    if (king == 0)
    {
        return -1;
    }

    unsigned long idx;
    _BitScanForward64(&idx, king);
    return static_cast<int>(idx);
}

bool Position::is_square_attacked(int sq, Color by) const
{
    Color opp = by == WHITE ? BLACK : WHITE;
    int file = sq % 8;
    int rank = sq / 8;

    // 1) pawns
    if (by == WHITE)
    {
        // white pawns attack up the board: +7, +9 from their POV → they come from rank-1
        if (file > 0)
        {
            int from = sq - 7;
            if (from >= 0 && (_bb[WHITE][PAWN] & (1ULL << from)))
            {
                return true;
            }
        }
        if (file < 7)
        {
            int from = sq - 9;
            if (from >= 0 && (_bb[WHITE][PAWN] & (1ULL << from)))
            {
                return true;
            }
        }
    }
    else // by == BLACK
    {
        // black pawns attack down the board: -7, -9 → they come from rank+1
        if (file > 0)
        {
            int from = sq + 9;
            if (from < 64 && (_bb[BLACK][PAWN] & (1ULL << from)))
            {
                return true;
            }
        }
        if (file < 7)
        {
            int from = sq + 7;
            if (from < 64 && (_bb[BLACK][PAWN] & (1ULL << from)))
            {
                return true;
            }
        }
    }

    // 2) knights
    {
        static const int kd[8] = { 17, 15, 10, 6, -6, -10, -15, -17 };
        for (int d : kd)
        {
            int from = sq + d;
            if (from < 0 || from >= 64)
            {
                continue;
            }
            int ff = from % 8, rf = from / 8;
            if (std::abs(ff - file) > 2 || std::abs(rf - rank) > 2)
            {
                continue;
            }
            if (_bb[by][KNIGHT] & (1ULL << from))
            {
                return true;
            }
        }
    }

    // helper lambda to see if a square has ANY piece
    auto has_any = [&](int s) -> bool {
        Bitboard mask = 1ULL << s;
        for (int c = 0; c < COLOR_NB; ++c)
        {
            for (int p = 0; p < PIECE_TYPE_NB; ++p)
            {
                if (_bb[c][p] & mask)
                {
                    return true;
                }
            }
        }
        return false;
    };

    // 3) rook/queen lines (this is the one your example needs)
    {
        const int dirs[4] = { 8, -8, 1, -1 };
        for (int d : dirs)
        {
            int cur = sq;
            while (true)
            {
                int prevFile = cur % 8;
                cur += d;
                if (cur < 0 || cur >= 64)
                {
                    break;
                }
                int curFile = cur % 8;
                // prevent wrap on +/-1
                if ((d == 1 || d == -1) && std::abs(curFile - prevFile) != 1)
                {
                    break;
                }

                Bitboard mask = 1ULL << cur;

                // piece of attacker?
                if ( (_bb[by][ROOK] & mask) || (_bb[by][QUEEN] & mask) )
                {
                    return true;
                }

                // any piece stops further sliding
                if (has_any(cur))
                {
                    break;
                }
            }
        }
    }

    // 4) bishop/queen diagonals
    {
        const int dirs[4] = { 9, 7, -7, -9 };
        for (int d : dirs)
        {
            int cur = sq;
            while (true)
            {
                int prevFile = cur % 8;
                int prevRank = cur / 8;
                cur += d;
                if (cur < 0 || cur >= 64)
                {
                    break;
                }
                int curFile = cur % 8;
                int curRank = cur / 8;
                if (std::abs(curFile - prevFile) != 1 || std::abs(curRank - prevRank) != 1)
                {
                    break;
                }

                Bitboard mask = 1ULL << cur;

                if ( (_bb[by][BISHOP] & mask) || (_bb[by][QUEEN] & mask) )
                {
                    return true;
                }

                if (has_any(cur))
                {
                    break;
                }
            }
        }
    }

    // 5) king
    {
        static const int kd2[8] = { 8, -8, 1, -1, 9, 7, -7, -9 };
        for (int d : kd2)
        {
            int from = sq + d;
            if (from < 0 || from >= 64)
            {
                continue;
            }
            int ff = from % 8, rf = from / 8;
            if (std::abs(ff - file) > 1 || std::abs(rf - rank) > 1)
            {
                continue;
            }
            if (_bb[by][KING] & (1ULL << from))
            {
                return true;
            }
        }
    }

    return false;
}

Position Position::make_copy_and_move(const std::string& uciMove) const
{
    Position p = *this;
    p.make_uci_move(uciMove);
    return p;
}

void Position::print() const
{
    // Make a combined board so we can see which pieces is where
    char board[64];
    for (int i = 0; i < 64; ++i)
    {
        board[i] = '.';
    }

    auto put = [&](Color c, PieceType pt, char ch)
    {
        Bitboard bb = _bb[c][pt];
        while (bb)
        {
            unsigned long index;
            _BitScanForward64(&index, bb);
            int sq = static_cast<int>(index);
            bb &= bb - 1;
            board[sq] = ch;
        }
    };

    put(WHITE, PAWN,    'P');
    put(WHITE, ROOK,    'R');
    put(WHITE, KNIGHT,  'N');
    put(WHITE, BISHOP,  'B');
    put(WHITE, QUEEN,   'Q');
    put(WHITE, KING,    'K');
    put(BLACK, PAWN,    'p');
    put(BLACK, ROOK,    'r');
    put(BLACK, KNIGHT,  'n');
    put(BLACK, BISHOP,  'b');
    put(BLACK, QUEEN,   'q');
    put(BLACK, KING,    'k');

    std::cout << "\nSide to move: " << (_sideToMove == WHITE ? "White" : "Black") << "\n";

    for (int rank = 7; rank >= 0; --rank)
    {
        std::cout << rank + 1 << " ";
        for (int file = 0; file < 8; ++file)
        {
            std::cout << board[file + rank * 8] << ' ';
        }
        std::cout << "\n";
    }
    std::cout << "  a b c d e f g h\n\n";
}

void Position::make_uci_move(const std::string& uciMove)
{
    if (uciMove.size() < 4) return;

    int fromSq = square_from_uci(uciMove, 0);
    int toSq = square_from_uci(uciMove, 2);

    // Find which piece is on fromSq
    Color mover = _sideToMove;
    Color opp = (mover == WHITE) ? BLACK : WHITE;

    // 1. Find moving piece
    PieceType movingPt = PIECE_TYPE_NB;
    for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
    {
        if (_bb[mover][pt] & (1ULL << fromSq))
        {
            movingPt = static_cast<PieceType>(pt);
            break;
        }
    }

    if (movingPt == PIECE_TYPE_NB)
    {
        _sideToMove = opp;
        return;
    }

    // 2. remove opponent piece on target (the important line!)
    Bitboard toMaskInv = ~(1ULL << toSq);
    for (int pt = 0; pt < PIECE_TYPE_NB; ++pt)
    {
        _bb[opp][pt] &= toMaskInv;
    }

    // 3. move our piece
    _bb[mover][movingPt] &= ~(1ULL << fromSq);
    _bb[mover][movingPt] |= (1ULL << toSq);

    // TODO: promotions, castling, en passant
    
    _sideToMove = opp;
}

