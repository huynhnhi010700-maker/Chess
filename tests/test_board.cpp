#include "test_framework.hpp"
#include "test_helpers.hpp"

using namespace th;

// ---------- Khoi tao & truy cap o co ----------

TEST(Board_InitialPieceCounts) {
    Board b;
    for (Side s : {Piece::Red, Piece::Black}) {
        CHECK_EQ(count(b, Piece::General, s), 1);
        CHECK_EQ(count(b, Piece::Advisor, s), 2);
        CHECK_EQ(count(b, Piece::Elephant, s), 2);
        CHECK_EQ(count(b, Piece::Horse, s), 2);
        CHECK_EQ(count(b, Piece::Rook, s), 2);
        CHECK_EQ(count(b, Piece::Cannon, s), 2);
        CHECK_EQ(count(b, Piece::Soldier, s), 5);
    }
}

TEST(Board_InitialPositions) {
    Board b;
    CHECK(b.get(9, 4).type == Piece::General && b.get(9, 4).side == Piece::Red);
    CHECK(b.get(0, 4).type == Piece::General && b.get(0, 4).side == Piece::Black);
    CHECK(b.get(9, 0).type == Piece::Rook && b.get(9, 8).type == Piece::Rook);
    CHECK(b.get(7, 1).type == Piece::Cannon && b.get(7, 7).type == Piece::Cannon);
    CHECK(b.get(2, 1).type == Piece::Cannon && b.get(2, 7).type == Piece::Cannon);
    for (int c = 0; c < 9; c += 2) {
        CHECK(b.get(6, c).type == Piece::Soldier && b.get(6, c).side == Piece::Red);
        CHECK(b.get(3, c).type == Piece::Soldier && b.get(3, c).side == Piece::Black);
    }
    CHECK(b.get(4, 4).type == Piece::Empty);
    CHECK(b.get(5, 4).type == Piece::Empty);
}

TEST(Board_InBounds) {
    Board b;
    CHECK(b.inBounds(0, 0));
    CHECK(b.inBounds(9, 8));
    CHECK_FALSE(b.inBounds(-1, 0));
    CHECK_FALSE(b.inBounds(0, -1));
    CHECK_FALSE(b.inBounds(10, 0));
    CHECK_FALSE(b.inBounds(0, 9));
}

TEST(Board_GetOutOfBoundsReturnsEmpty) {
    Board b;
    CHECK(b.get(-1, 0).type == Piece::Empty);
    CHECK(b.get(0, 9).side == Piece::None);
    CHECK(b.get(10, 10).type == Piece::Empty);
}

TEST(Board_SetOutOfBoundsIsIgnored) {
    Board b;
    std::string before = b.serialize();
    b.set(-1, 0, Piece(Piece::Rook, Piece::Red));
    b.set(10, 3, Piece(Piece::Rook, Piece::Red));
    CHECK_EQ(b.serialize(), before);
}

TEST(Board_SetAndGet) {
    Board b = emptyBoard();
    b.set(4, 4, Piece(Piece::Horse, Piece::Black));
    CHECK(b.get(4, 4).type == Piece::Horse);
    CHECK(b.get(4, 4).side == Piece::Black);
}

TEST(Board_ClearRemovesEverything) {
    Board b;
    b.clear();
    for (int r = 0; r < 10; ++r)
        for (int c = 0; c < 9; ++c) CHECK(b.get(r, c).type == Piece::Empty);
    CHECK_FALSE(b.hasGeneral(Piece::Red));
    CHECK_FALSE(b.hasGeneral(Piece::Black));
}

TEST(Board_ResetRestoresInitialPosition) {
    Board fresh, b;
    b.clear();
    b.set(5, 5, Piece(Piece::Rook, Piece::Red));
    b.reset();
    CHECK_EQ(b.serialize(), fresh.serialize());
}

TEST(Board_HasGeneral) {
    Board b;
    CHECK(b.hasGeneral(Piece::Red));
    CHECK(b.hasGeneral(Piece::Black));
    b.set(9, 4, Piece());
    CHECK_FALSE(b.hasGeneral(Piece::Red));
    CHECK(b.hasGeneral(Piece::Black));
}

// ---------- apply ----------

TEST(Board_ApplyMovesPiece) {
    Board b;
    CHECK(b.apply(Move(6, 0, 5, 0)));
    CHECK(b.get(6, 0).type == Piece::Empty);
    CHECK(b.get(5, 0).type == Piece::Soldier);
    CHECK(b.get(5, 0).side == Piece::Red);
}

TEST(Board_ApplyCapturesTarget) {
    Board b = emptyBoard();
    b.set(5, 0, Piece(Piece::Rook, Piece::Red));
    b.set(5, 8, Piece(Piece::Rook, Piece::Black));
    CHECK(b.apply(Move(5, 0, 5, 8)));
    CHECK_EQ(count(b, Piece::Rook, Piece::Black), 0);
    CHECK_EQ(count(b, Piece::Rook, Piece::Red), 1);
}

TEST(Board_ApplyRejectsInvalidMoves) {
    Board b;
    CHECK_FALSE(b.apply(Move(5, 5, 4, 5)));    // o xuat phat trong
    CHECK_FALSE(b.apply(Move(6, 0, -1, 0)));   // dich ngoai ban
    CHECK_FALSE(b.apply(Move(-1, 0, 5, 0)));   // nguon ngoai ban
}

// ---------- Luat tong the: so nuoc di, chieu, ghim quan ----------

TEST(Board_InitialLegalMoveCount_IsStandard44) {
    // Cờ tướng: moi ben co dung 44 nuoc di hop le o the co ban dau.
    Board b;
    CHECK_EQ((int)b.legalMoves(Piece::Red).size(), 44);
    CHECK_EQ((int)b.legalMoves(Piece::Black).size(), 44);
}

TEST(Board_LegalMovesHaveNoDuplicates) {
    Board b;
    CHECK_FALSE(hasDuplicates(b.legalMoves(Piece::Red)));
    CHECK_FALSE(hasDuplicates(b.legalMoves(Piece::Black)));
}

TEST(Board_LegalFromEmptySquareIsEmpty) {
    Board b;
    CHECK(b.legalFrom(5, 4).empty());
    CHECK(b.legalFrom(-1, -1).empty());
}

TEST(Board_NoCheckInInitialPosition) {
    Board b;
    CHECK_FALSE(b.inCheck(Piece::Red));
    CHECK_FALSE(b.inCheck(Piece::Black));
}

TEST(Board_InCheckByRook) {
    Board b = emptyBoard();                       // Do: (9,3), Den: (0,5)
    b.set(5, 3, Piece(Piece::Rook, Piece::Black)); // Xe Den chieu cot 3
    CHECK(b.inCheck(Piece::Red));
    CHECK_FALSE(b.inCheck(Piece::Black));
}

TEST(Board_InCheckByCannonNeedsExactlyOneScreen) {
    Board b = emptyBoard();
    b.set(2, 3, Piece(Piece::Cannon, Piece::Black));
    CHECK_FALSE(b.inCheck(Piece::Red));            // khong co ngoi -> khong chieu
    b.set(6, 3, Piece(Piece::Soldier, Piece::Red)); // 1 quan lam ngoi
    CHECK(b.inCheck(Piece::Red));
    b.set(5, 3, Piece(Piece::Soldier, Piece::Red)); // 2 quan chan -> het chieu
    CHECK_FALSE(b.inCheck(Piece::Red));
}

TEST(Board_InCheckByHorse) {
    Board b = emptyBoard();
    b.set(7, 2, Piece(Piece::Horse, Piece::Black)); // (7,2) -> (9,3) : cheo "nhat" , chan o (8,2)
    CHECK(b.inCheck(Piece::Red));
    b.set(8, 2, Piece(Piece::Soldier, Piece::Red)); // can chan Ma
    CHECK_FALSE(b.inCheck(Piece::Red));
}

TEST(Board_FlyingGeneralsCountAsCheck) {
    Board b = emptyBoard(false);
    b.set(9, 4, Piece(Piece::General, Piece::Red));
    b.set(0, 4, Piece(Piece::General, Piece::Black));
    CHECK(b.inCheck(Piece::Red));
    CHECK(b.inCheck(Piece::Black));
    b.set(5, 4, Piece(Piece::Soldier, Piece::Red)); // co quan o giua -> het lo mat
    CHECK_FALSE(b.inCheck(Piece::Red));
    CHECK_FALSE(b.inCheck(Piece::Black));
}

TEST(Board_InCheckWithoutGeneralReturnsTrue) {
    // Hanh vi hien tai cua code: khong co Tuong => coi nhu bi chieu.
    Board b = emptyBoard(false);
    CHECK(b.inCheck(Piece::Red));
    CHECK(b.inCheck(Piece::Black));
}

TEST(Board_PinnedPieceCannotLeaveLine) {
    // Xe Do (5,4) bi Xe Den (0,4) ghim truoc Tuong Do (9,4).
    Board b = emptyBoard(false);
    b.set(9, 4, Piece(Piece::General, Piece::Red));
    b.set(0, 3, Piece(Piece::General, Piece::Black));
    b.set(5, 4, Piece(Piece::Rook, Piece::Red));
    b.set(0, 4, Piece(Piece::Rook, Piece::Black));
    auto moves = b.legalFrom(5, 4);
    CHECK_EQ((int)moves.size(), 8);  // chi di doc cot 4: 5 len (ke ca an Xe Den) + 3 xuong
    for (const Move& m : moves) CHECK_EQ(m.tc, 4);
    CHECK(hasMove(moves, 5, 4, 0, 4));  // an duoc Xe Den
}

TEST(Board_PieceBetweenFlyingGeneralsIsPinned) {
    Board b = emptyBoard(false);
    b.set(9, 4, Piece(Piece::General, Piece::Red));
    b.set(0, 4, Piece(Piece::General, Piece::Black));
    b.set(5, 4, Piece(Piece::Horse, Piece::Red));
    // Ma khong duoc roi cot 4 vi se lo mat tuong -> khong co nuoc nao (Ma khong di doc duoc).
    CHECK(b.legalFrom(5, 4).empty());
}

TEST(Board_MustResolveCheck) {
    // Tuong Do (9,3) bi Xe Den chieu o cot 3. Chi nhung nuoc thoat chieu moi hop le.
    Board b = emptyBoard();
    b.set(5, 3, Piece(Piece::Rook, Piece::Black));
    b.set(6, 0, Piece(Piece::Soldier, Piece::Red)); // quan khong lien quan
    CHECK(b.inCheck(Piece::Red));
    auto all = b.legalMoves(Piece::Red);
    CHECK(!all.empty());
    for (const Move& m : all) {
        Board next = b;
        next.apply(m);
        CHECK_FALSE(next.inCheck(Piece::Red));
    }
    CHECK_FALSE(hasMove(all, 6, 0, 5, 0));  // tien Tot khong giai duoc chieu
}

// ---------- Luu / nap ban co ----------

TEST(Board_SerializeRoundTrip) {
    Board a;
    a.apply(Move(6, 0, 5, 0));
    a.apply(Move(0, 1, 2, 2));
    Board b;
    b.clear();
    CHECK(b.deserialize(a.serialize()));
    CHECK_EQ(a.serialize(), b.serialize());
}

TEST(Board_DeserializeRejectsTooShort) {
    Board b;
    std::string before = b.serialize();
    CHECK_FALSE(b.deserialize("1 2 3"));
    CHECK_EQ(b.serialize(), before);  // ban co cu khong bi hong
}

TEST(Board_DeserializeRejectsOutOfRangeCode) {
    Board b;
    std::string before = b.serialize();
    std::string data;
    for (int i = 0; i < 90; ++i) data += (i == 10 ? "9 " : "0 ");
    CHECK_FALSE(b.deserialize(data));
    CHECK_EQ(b.serialize(), before);
}

TEST(Board_DeserializeRejectsGarbage) {
    Board b;
    CHECK_FALSE(b.deserialize("abc xyz"));
    CHECK_FALSE(b.deserialize(""));
}
