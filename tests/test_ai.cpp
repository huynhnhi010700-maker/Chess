#include "test_framework.hpp"
#include "test_helpers.hpp"
#include "../src/ai/ComputerPlayer.hpp"
#include "../src/core/Game.hpp"

using namespace th;

static Piece R(Piece::Type t) { return Piece(t, Piece::Red); }
static Piece B(Piece::Type t) { return Piece(t, Piece::Black); }

static bool isLegal(const Board& b, Piece::Side side, const Move& m) {
    for (const Move& x : b.legalMoves(side)) if (x.same(m)) return true;
    return false;
}

// Do chieu bi 1 nuoc bang Xe (5,0)->(0,0).
static Board mateInOneBoard() {
    Board b = emptyBoard(false);
    b.set(9, 3, R(Piece::General));
    b.set(0, 4, B(Piece::General));
    b.set(5, 0, R(Piece::Rook));
    b.set(1, 8, R(Piece::Rook));
    return b;
}

TEST(AI_ReturnsLegalMoveFromStartForEveryDifficulty) {
    ComputerPlayer ai;
    Board b;
    for (int difficulty = 0; difficulty <= 2; ++difficulty) {
        Move m = ai.choose(b, Piece::Red, difficulty);
        CHECK(isLegal(b, Piece::Red, m));
    }
}

TEST(AI_PlaysBlackToo) {
    ComputerPlayer ai;
    Board b;
    for (int difficulty = 0; difficulty <= 2; ++difficulty) {
        Move m = ai.choose(b, Piece::Black, difficulty);
        CHECK(isLegal(b, Piece::Black, m));
    }
}

TEST(AI_ReturnsSentinelWhenNoLegalMoves) {
    Board b = mateInOneBoard();
    b.apply(Move(5, 0, 0, 0));  // Den bi chieu bi
    CHECK(b.legalMoves(Piece::Black).empty());
    ComputerPlayer ai;
    Move m = ai.choose(b, Piece::Black, 1);
    CHECK_EQ(m.fr, -1);
    CHECK_EQ(m.fc, -1);
    CHECK_EQ(m.tr, -1);
    CHECK_EQ(m.tc, -1);
}

TEST(AI_FindsMateInOneOnAllDifficulties) {
    ComputerPlayer ai;
    for (int difficulty = 0; difficulty <= 2; ++difficulty) {
        Board b = mateInOneBoard();
        Move m = ai.choose(b, Piece::Red, difficulty);
        CHECK(isLegal(b, Piece::Red, m));
        b.apply(m);
        CHECK(b.legalMoves(Piece::Black).empty());   // Den het nuoc di = thua
        CHECK(b.inCheck(Piece::Black));
    }
}

// Muc 0 (de) cu y uu tien nuoc chieu hon an quan, nen chi kiem tra muc 1 va 2.
TEST(AI_CapturesUndefendedRook) {
    ComputerPlayer ai;
    for (int difficulty = 1; difficulty <= 2; ++difficulty) {
        Board b = emptyBoard();
        b.set(5, 0, R(Piece::Rook));
        b.set(5, 8, B(Piece::Rook));  // khong ai bao ve
        Move m = ai.choose(b, Piece::Red, difficulty);
        CHECK(isLegal(b, Piece::Red, m));
        CHECK(m.tr == 5 && m.tc == 8);
    }
}

TEST(AI_DoesNotModifyTheBoardItIsGiven) {
    ComputerPlayer ai;
    Board b;
    std::string before = b.serialize();
    ai.choose(b, Piece::Red, 2);
    CHECK_EQ(b.serialize(), before);
}

// Kiem thu tich hop: hai may tu danh voi nhau qua Game::makeMove.
// Moi nuoc may chon phai duoc Game chap nhan.
TEST(AI_SelfPlayProducesOnlyAcceptedMoves) {
    ComputerPlayer ai;
    Game g;
    g.start(Game::HumanVsHuman, 120.f);
    for (int ply = 0; ply < 30 && g.state == Game::Playing; ++ply) {
        Move m = ai.choose(g.board, g.turn, ply % 2);  // luan phien muc 0 va 1
        CHECK(m.fr >= 0);
        CHECK(g.makeMove(m));
    }
    CHECK(g.moves.size() > 0);
}
