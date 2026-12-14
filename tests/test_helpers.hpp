#pragma once
#include "../src/core/Board.hpp"
#include <vector>

namespace th {

using Side = Piece::Side;
using Type = Piece::Type;

// Ban co trong, chi co 2 Tuong dat lech cot de khong bi "lo mat tuong".
// LUU Y: Board::inCheck() tra ve true neu khong co Tuong, nen moi test nuoc di
// deu phai co du 2 Tuong tren ban.
// Hang 0 = phia Den (tren), hang 9 = phia Do (duoi).
inline Board emptyBoard(bool withGenerals = true) {
    Board b;
    b.clear();
    if (withGenerals) {
        b.set(9, 3, Piece(Piece::General, Piece::Red));
        b.set(0, 5, Piece(Piece::General, Piece::Black));
    }
    return b;
}

inline bool hasMove(const std::vector<Move>& v, int fr, int fc, int tr, int tc) {
    for (const Move& m : v) if (m.fr == fr && m.fc == fc && m.tr == tr && m.tc == tc) return true;
    return false;
}

inline bool hasDuplicates(const std::vector<Move>& v) {
    for (size_t i = 0; i < v.size(); ++i)
        for (size_t j = i + 1; j < v.size(); ++j)
            if (v[i].same(v[j])) return true;
    return false;
}

inline int count(const Board& b, Piece::Type t, Piece::Side s) {
    int n = 0;
    for (int r = 0; r < 10; ++r)
        for (int c = 0; c < 9; ++c) {
            Piece p = b.get(r, c);
            if (p.type == t && p.side == s) ++n;
        }
    return n;
}

}  // namespace th
