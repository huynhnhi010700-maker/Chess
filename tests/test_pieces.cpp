#include "test_framework.hpp"
#include "test_helpers.hpp"

using namespace th;

static Piece R(Piece::Type t) { return Piece(t, Piece::Red); }
static Piece B(Piece::Type t) { return Piece(t, Piece::Black); }

// ================= XE (Rook) =================

TEST(Rook_OpenBoardHas17Moves) {
    Board b = emptyBoard();
    b.set(5, 4, R(Piece::Rook));
    CHECK_EQ((int)b.legalFrom(5, 4).size(), 17);  // 8 ngang + 9 doc
}

TEST(Rook_BlockedByFriendlyAndCapturesEnemy) {
    Board b = emptyBoard();
    b.set(5, 4, R(Piece::Rook));
    b.set(5, 6, R(Piece::Soldier));  // quan ta chan ben phai
    b.set(5, 2, B(Piece::Soldier));  // quan dich ben trai
    auto m = b.legalFrom(5, 4);
    CHECK(hasMove(m, 5, 4, 5, 5));
    CHECK_FALSE(hasMove(m, 5, 4, 5, 6));  // khong an quan minh
    CHECK_FALSE(hasMove(m, 5, 4, 5, 7));  // khong nhay qua quan chan
    CHECK(hasMove(m, 5, 4, 5, 2));        // an quan dich
    CHECK_FALSE(hasMove(m, 5, 4, 5, 1));  // khong di tiep sau khi an
    CHECK_EQ((int)m.size(), 12);
}

// ================= MA (Horse) =================

TEST(Horse_CenterHas8Moves) {
    Board b = emptyBoard();
    b.set(5, 4, R(Piece::Horse));
    CHECK_EQ((int)b.legalFrom(5, 4).size(), 8);
}

TEST(Horse_BlockedLegRemovesTwoMoves) {
    Board b = emptyBoard();
    b.set(5, 4, R(Piece::Horse));
    b.set(4, 4, R(Piece::Soldier));  // chan chan Ma phia tren
    auto m = b.legalFrom(5, 4);
    CHECK_EQ((int)m.size(), 6);
    CHECK_FALSE(hasMove(m, 5, 4, 3, 3));
    CHECK_FALSE(hasMove(m, 5, 4, 3, 5));
}

TEST(Horse_BlockedByEnemyLegToo) {
    Board b = emptyBoard();
    b.set(5, 4, R(Piece::Horse));
    b.set(5, 5, B(Piece::Soldier));  // quan DICH o chan Ma cung van ca
    auto m = b.legalFrom(5, 4);
    CHECK_FALSE(hasMove(m, 5, 4, 4, 6));
    CHECK_FALSE(hasMove(m, 5, 4, 6, 6));
}

TEST(Horse_CornerHasOnly2Moves) {
    Board b = emptyBoard();
    b.set(9, 0, R(Piece::Horse));
    auto m = b.legalFrom(9, 0);
    CHECK_EQ((int)m.size(), 2);
    CHECK(hasMove(m, 9, 0, 7, 1));
    CHECK(hasMove(m, 9, 0, 8, 2));
}

TEST(Horse_CannotCaptureOwnPiece) {
    Board b = emptyBoard();
    b.set(5, 4, R(Piece::Horse));
    b.set(3, 3, R(Piece::Soldier));
    CHECK_FALSE(hasMove(b.legalFrom(5, 4), 5, 4, 3, 3));
}

// ================= PHAO (Cannon) =================

TEST(Cannon_MovesLikeRookWhenNotCapturing) {
    Board b = emptyBoard();
    b.set(5, 4, R(Piece::Cannon));
    CHECK_EQ((int)b.legalFrom(5, 4).size(), 17);
}

TEST(Cannon_CapturesOverExactlyOneScreen) {
    Board b = emptyBoard();
    b.set(5, 4, R(Piece::Cannon));
    b.set(3, 4, R(Piece::Soldier));  // ngoi
    b.set(1, 4, B(Piece::Soldier));  // muc tieu
    auto m = b.legalFrom(5, 4);
    CHECK(hasMove(m, 5, 4, 1, 4));
    CHECK(hasMove(m, 5, 4, 4, 4));        // di thuong truoc khi toi ngoi
    CHECK_FALSE(hasMove(m, 5, 4, 3, 4));  // khong an quan minh (ngoi)
    CHECK_FALSE(hasMove(m, 5, 4, 2, 4));  // khong di thuong sau ngoi
}

TEST(Cannon_CannotCaptureWithoutScreen) {
    Board b = emptyBoard();
    b.set(5, 4, R(Piece::Cannon));
    b.set(4, 4, B(Piece::Soldier));  // dich sat ben, khong co ngoi
    auto m = b.legalFrom(5, 4);
    CHECK_FALSE(hasMove(m, 5, 4, 4, 4));
}

TEST(Cannon_CannotCaptureSecondPieceBehindScreen) {
    Board b = emptyBoard();
    b.set(5, 4, R(Piece::Cannon));
    b.set(4, 4, R(Piece::Soldier));  // ngoi
    b.set(3, 4, B(Piece::Soldier));  // dich dau tien sau ngoi -> an duoc
    b.set(2, 4, B(Piece::Rook));     // dich thu hai -> khong an duoc
    auto m = b.legalFrom(5, 4);
    CHECK(hasMove(m, 5, 4, 3, 4));
    CHECK_FALSE(hasMove(m, 5, 4, 2, 4));
}

TEST(Cannon_CannotCaptureOwnPieceBehindScreen) {
    Board b = emptyBoard();
    b.set(5, 4, R(Piece::Cannon));
    b.set(4, 4, R(Piece::Soldier));
    b.set(3, 4, R(Piece::Rook));
    CHECK_FALSE(hasMove(b.legalFrom(5, 4), 5, 4, 3, 4));
}

TEST(Cannon_InitialPosition_JumpsToCaptureHorse) {
    Board b;
    auto m = b.legalFrom(7, 1);                  // Phao Do ben trai
    CHECK(hasMove(m, 7, 1, 0, 1));               // Phao Den (2,1) la ngoi -> an Ma Den (0,1)
    CHECK_FALSE(hasMove(m, 7, 1, 2, 1));         // khong an duoc Phao Den truc tiep
    CHECK(hasMove(m, 7, 1, 7, 4));               // di ngang vao giua (phao dau)
}

// ================= TUONG (Elephant) =================

TEST(Elephant_StartingMoves) {
    Board b;
    auto m = b.legalFrom(9, 2);
    CHECK_EQ((int)m.size(), 2);
    CHECK(hasMove(m, 9, 2, 7, 0));
    CHECK(hasMove(m, 9, 2, 7, 4));
}

TEST(Elephant_BlockedEye) {
    Board b;
    b.set(8, 3, R(Piece::Soldier));  // chan mat Tuong
    auto m = b.legalFrom(9, 2);
    CHECK_EQ((int)m.size(), 1);
    CHECK_FALSE(hasMove(m, 9, 2, 7, 4));
}

TEST(Elephant_CannotCrossRiver) {
    Board b = emptyBoard();
    b.set(5, 2, R(Piece::Elephant));   // hang 5 = sat song, phia Do
    auto m = b.legalFrom(5, 2);
    CHECK_EQ((int)m.size(), 2);
    for (const Move& x : m) CHECK(x.tr >= 5);
}

TEST(Elephant_BlackCannotCrossRiver) {
    Board b = emptyBoard();
    b.set(4, 2, B(Piece::Elephant));
    auto m = b.legalFrom(4, 2);
    CHECK_EQ((int)m.size(), 2);
    for (const Move& x : m) CHECK(x.tr <= 4);
}

// ================= SI (Advisor) =================

TEST(Advisor_CenterOfPalace) {
    Board b = emptyBoard();                  // Tuong Do o (9,3)
    b.set(8, 4, R(Piece::Advisor));
    auto m = b.legalFrom(8, 4);
    CHECK_EQ((int)m.size(), 3);              // (9,3) bi Tuong minh chiem
    CHECK_FALSE(hasMove(m, 8, 4, 9, 3));
    CHECK(hasMove(m, 8, 4, 7, 3));
    CHECK(hasMove(m, 8, 4, 7, 5));
    CHECK(hasMove(m, 8, 4, 9, 5));
}

TEST(Advisor_CornerOfPalaceHasOnlyOneMove) {
    Board b = emptyBoard();
    b.set(7, 3, R(Piece::Advisor));
    auto m = b.legalFrom(7, 3);
    CHECK_EQ((int)m.size(), 1);
    CHECK(hasMove(m, 7, 3, 8, 4));
}

TEST(Advisor_MovesDiagonallyOnly) {
    Board b = emptyBoard();
    b.set(8, 4, R(Piece::Advisor));
    for (const Move& m : b.legalFrom(8, 4)) {
        CHECK_EQ(std::abs(m.tr - m.fr), 1);
        CHECK_EQ(std::abs(m.tc - m.fc), 1);
    }
}

// ================= TUONG (General) =================

// Hai Tuong cung cot 4 nhung co 1 Tot Do o giua -> khong bi "lo mat tuong".
static Board generalsSeparatedBySoldier() {
    Board b = emptyBoard(false);
    b.set(9, 4, R(Piece::General));
    b.set(0, 4, B(Piece::General));
    b.set(5, 4, R(Piece::Soldier));
    return b;
}

TEST(General_StaysInsidePalace) {
    Board b = generalsSeparatedBySoldier();
    auto m = b.legalFrom(9, 4);
    for (const Move& x : m) {
        CHECK(x.tr >= 7 && x.tr <= 9);
        CHECK(x.tc >= 3 && x.tc <= 5);
    }
    CHECK(hasMove(m, 9, 4, 8, 4));
    CHECK(hasMove(m, 9, 4, 9, 3));
    CHECK(hasMove(m, 9, 4, 9, 5));
}

TEST(General_HasExactlyThreeMovesFromBackCenter) {
    Board b = generalsSeparatedBySoldier();
    CHECK_EQ((int)b.legalFrom(9, 4).size(), 3);
}

TEST(General_NoDuplicateMoves) {
    Board b = generalsSeparatedBySoldier();
    b.set(9, 4, Piece());
    b.set(8, 4, R(Piece::General));
    auto m = b.legalFrom(8, 4);
    CHECK_FALSE(hasDuplicates(m));
    CHECK_EQ((int)m.size(), 4);  // 4 huong thang trong cung
}

TEST(General_CannotStepIntoAttackedSquare) {
    Board b = emptyBoard(false);
    b.set(9, 4, R(Piece::General));
    b.set(0, 3, B(Piece::General));       // cot 3: cam (9,3) vi lo mat tuong
    b.set(5, 5, B(Piece::Rook));          // cot 5: cam (9,5) vi bi Xe chieu
    auto m = b.legalFrom(9, 4);
    CHECK_EQ((int)m.size(), 1);
    CHECK(hasMove(m, 9, 4, 8, 4));
}

TEST(General_CanCaptureOpposingGeneralOnOpenFile) {
    Board b = emptyBoard(false);
    b.set(9, 4, R(Piece::General));
    b.set(0, 4, B(Piece::General));
    CHECK(hasMove(b.legalFrom(9, 4), 9, 4, 0, 4));
}

TEST(General_CannotCaptureOwnPiece) {
    Board b = emptyBoard();
    b.set(8, 3, R(Piece::Soldier));
    CHECK_FALSE(hasMove(b.legalFrom(9, 3), 9, 3, 8, 3));
}

// ================= TOT (Soldier) =================

TEST(Soldier_RedBeforeRiverMovesOnlyForward) {
    Board b = emptyBoard();
    b.set(6, 4, R(Piece::Soldier));
    auto m = b.legalFrom(6, 4);
    CHECK_EQ((int)m.size(), 1);
    CHECK(hasMove(m, 6, 4, 5, 4));
}

TEST(Soldier_RedAfterRiverMovesForwardAndSideways) {
    Board b = emptyBoard();
    b.set(4, 4, R(Piece::Soldier));
    auto m = b.legalFrom(4, 4);
    CHECK_EQ((int)m.size(), 3);
    CHECK(hasMove(m, 4, 4, 3, 4));
    CHECK(hasMove(m, 4, 4, 4, 3));
    CHECK(hasMove(m, 4, 4, 4, 5));
    CHECK_FALSE(hasMove(m, 4, 4, 5, 4));  // khong di lui
}

TEST(Soldier_BlackBeforeRiverMovesOnlyForward) {
    Board b = emptyBoard();
    b.set(3, 4, B(Piece::Soldier));
    auto m = b.legalFrom(3, 4);
    CHECK_EQ((int)m.size(), 1);
    CHECK(hasMove(m, 3, 4, 4, 4));
}

TEST(Soldier_BlackAfterRiverMovesForwardAndSideways) {
    Board b = emptyBoard();
    b.set(5, 4, B(Piece::Soldier));
    auto m = b.legalFrom(5, 4);
    CHECK_EQ((int)m.size(), 3);
    CHECK(hasMove(m, 5, 4, 6, 4));
    CHECK(hasMove(m, 5, 4, 5, 3));
    CHECK(hasMove(m, 5, 4, 5, 5));
}

TEST(Soldier_AtBoardEdgeHasFewerMoves) {
    Board b = emptyBoard();
    b.set(4, 0, R(Piece::Soldier));
    auto m = b.legalFrom(4, 0);
    CHECK_EQ((int)m.size(), 2);
    CHECK(hasMove(m, 4, 0, 3, 0));
    CHECK(hasMove(m, 4, 0, 4, 1));
}

TEST(Soldier_CanCaptureForward) {
    Board b = emptyBoard();
    b.set(6, 4, R(Piece::Soldier));
    b.set(5, 4, B(Piece::Rook));
    CHECK(hasMove(b.legalFrom(6, 4), 6, 4, 5, 4));
}

TEST(Soldier_BlockedByOwnPiece) {
    Board b = emptyBoard();
    b.set(6, 4, R(Piece::Soldier));
    b.set(5, 4, R(Piece::Rook));
    CHECK(b.legalFrom(6, 4).empty());
}

// ================= Quan dat sai vi tri =================

TEST(Pieces_MisplacedGeneralOrAdvisorHaveNoMoves) {
    Board b = emptyBoard();
    b.set(5, 4, R(Piece::Advisor));   // Si ngoai cung
    b.set(4, 1, R(Piece::Elephant));  // Tuong da qua song (vi tri khong hop le)
    CHECK(b.legalFrom(5, 4).empty());
    CHECK(b.legalFrom(4, 1).empty());
}
