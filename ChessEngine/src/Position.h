#pragma once

#include <cstdint>
#include <string>
#include <array>
#include <vector>

using Bitboard = std::uint64_t;

enum Color
{
    WHITE = 0,
    BLACK = 1,
    COLOR_NB = 2
};

enum PieceType
{
    PAWN = 0,
    KNIGHT = 1,
    BISHOP = 2,
    ROOK = 3,
    QUEEN = 4,
    KING = 5,
    PIECE_TYPE_NB = 6
};

// Square numbering: A1 = 0, B1 = 1, ...., H8 = 63
// files: a=0 ... h=7
inline int square_from_file_rank(int file, int rank)
{
    return rank * 8 + file;
}

class Position
{
public:
    Position();

    void set_startpos();
    void set_fen(const std::string& fen);

    int evaluate_material() const;

    // UCI move like "e2e4", "f1f3"
    // This is a VERY naive move maker, just to move a piece from src to dst.
    void make_uci_move(const std::string& uciMove);
    void print() const;
    void generate_pseudo_legal_moves(std::vector<std::string>& out) const;
    void generate_legal_moves(std::vector<std::string>& out) const;
    void generate_knight_moves(Color c, std::vector<std::string>& out) const;
    void generate_rook_moves(Color c, std::vector<std::string>& out) const;
    void generate_bishop_moves(Color c, std::vector<std::string>& out) const;
    void generate_queen_moves(Color c, std::vector<std::string>& out) const;
    void generate_king_moves(Color c, std::vector<std::string>& out) const;
    int find_king(Color c) const;
    bool is_square_attacked(int sq, Color by) const;
    
    Position make_copy_and_move(const std::string& uciMove) const;

    Bitboard pieces(Color c, PieceType pt) const
    {
        return _bb[c][pt];
    }

    Color side_to_move() const
    {
        return _sideToMove;
    }

    void set_side_to_move(Color c)
    {
        _sideToMove = c;
    }

private:
    // [color][pieceType]
    Bitboard _bb[COLOR_NB][PIECE_TYPE_NB]{};
    Color _sideToMove{WHITE};

    // 4 bits: white kingside, white queenside, black kingside, black queenside
    // K=1, Q=2, k=4, q=8
    int _castlingRights{0};
    int _epSquare{-1};      // -1 = no ep square
    int _halfmoveClock{1};
    int _fullmoveNumber{1};
    
    static int square_from_uci(const std::string& s, int index);
    void clear_square(int sq);
    void set_piece(Color c, PieceType pt, int sq);
};
