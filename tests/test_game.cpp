#include "test_framework.hpp"
#include "test_helpers.hpp"
#include "../src/core/Game.hpp"
#include "../src/core/Paths.hpp"

#include <filesystem>
#include <fstream>
#include <set>

using namespace th;
namespace fs = std::filesystem;

static Piece R(Piece::Type t) { return Piece(t, Piece::Red); }
static Piece B(Piece::Type t) { return Piece(t, Piece::Black); }

// File tam nam trong thu muc temp cua he dieu hanh, tu xoa khi het pham vi.
struct TempFile {
    fs::path path;
    explicit TempFile(const std::string& name) : path(fs::temp_directory_path() / name) {
        std::error_code ec; fs::remove(path, ec);
    }
    ~TempFile() { std::error_code ec; fs::remove(path, ec); }
    std::string str() const { return path.string(); }
};

// Vi tri chieu bi 1 nuoc: Do danh Xe (5,0)->(0,0) la chieu bi Tuong Den.
static void setupMateInOne(Game& g) {
    g.startEmpty(Game::HumanVsHuman, 120.f);
    g.board.set(9, 3, R(Piece::General));
    g.board.set(0, 4, B(Piece::General));
    g.board.set(5, 0, R(Piece::Rook));
    g.board.set(1, 8, R(Piece::Rook));
}

// ---------- Khoi dong van ----------

TEST(Game_StartSetsInitialState) {
    Game g;
    g.start(Game::HumanVsHuman, 90.f);
    CHECK(g.state == Game::Playing);
    CHECK(g.turn == Piece::Red);
    CHECK(g.mode == Game::HumanVsHuman);
    CHECK_EQ(g.redTime, 90.f);
    CHECK_EQ(g.blackTime, 90.f);
    CHECK(g.moves.empty());
    CHECK(g.log.empty());
    CHECK_FALSE(g.hasLast);
    CHECK_EQ(g.board.serialize(), Board().serialize());
}

TEST(Game_StartResetsPreviousGame) {
    Game g;
    g.start(Game::HumanVsHuman, 120.f);
    CHECK(g.makeMove(Move(6, 0, 5, 0)));
    g.start(Game::HumanVsAI, 120.f);
    CHECK(g.mode == Game::HumanVsAI);
    CHECK(g.moves.empty());
    CHECK(g.log.empty());
    CHECK(g.turn == Piece::Red);
    CHECK_EQ(g.board.serialize(), Board().serialize());
}

TEST(Game_StartEmptyClearsBoard) {
    Game g;
    g.startEmpty(Game::HumanVsHuman, 120.f);
    CHECK_FALSE(g.board.hasGeneral(Piece::Red));
    CHECK(g.state == Game::Playing);
}

// ---------- makeMove ----------

TEST(Game_LegalMoveSwitchesTurnAndRecordsHistory) {
    Game g;
    g.start(Game::HumanVsHuman, 120.f);
    g.redTime = 50.f;
    CHECK(g.makeMove(Move(6, 0, 5, 0)));
    CHECK(g.turn == Piece::Black);
    CHECK_EQ((int)g.moves.size(), 1);
    CHECK_EQ((int)g.log.size(), 1);
    CHECK(g.hasLast);
    CHECK(g.lastMove.same(Move(6, 0, 5, 0)));
    CHECK(g.board.get(5, 0).type == Piece::Soldier);
    CHECK(g.board.get(6, 0).type == Piece::Empty);
    CHECK_EQ(g.redTime, 120.f);    // dong ho luot moi duoc dat lai
    CHECK_EQ(g.blackTime, 120.f);
}

TEST(Game_PlayersAlternate) {
    Game g;
    g.start(Game::HumanVsHuman, 120.f);
    CHECK(g.makeMove(Move(6, 0, 5, 0)));
    CHECK(g.turn == Piece::Black);
    CHECK(g.makeMove(Move(3, 0, 4, 0)));
    CHECK(g.turn == Piece::Red);
    CHECK_EQ((int)g.moves.size(), 2);
}

TEST(Game_RejectsMovingOpponentPiece) {
    Game g;
    g.start(Game::HumanVsHuman, 120.f);
    CHECK_FALSE(g.makeMove(Move(3, 0, 4, 0)));  // luot Do nhung di quan Den
    CHECK(g.turn == Piece::Red);
    CHECK(g.moves.empty());
}

TEST(Game_RejectsIllegalMoveWithoutChangingState) {
    Game g;
    g.start(Game::HumanVsHuman, 120.f);
    std::string before = g.board.serialize();
    CHECK_FALSE(g.makeMove(Move(6, 0, 4, 0)));  // Tot di 2 o
    CHECK_FALSE(g.makeMove(Move(5, 5, 4, 5)));  // o trong
    CHECK_FALSE(g.makeMove(Move(9, 0, 5, 0)));  // Xe bi Tot chan... (qua quan minh)
    CHECK_EQ(g.board.serialize(), before);
    CHECK(g.turn == Piece::Red);
    CHECK(g.moves.empty());
    CHECK(g.log.empty());
}

TEST(Game_RejectsMoveThatExposesOwnGeneral) {
    Game g;
    g.startEmpty(Game::HumanVsHuman, 120.f);
    g.board.set(9, 4, R(Piece::General));
    g.board.set(0, 3, B(Piece::General));
    g.board.set(5, 4, R(Piece::Rook));
    g.board.set(0, 4, B(Piece::Rook));   // Xe Do (5,4) dang bi ghim
    CHECK_FALSE(g.makeMove(Move(5, 4, 5, 0)));
    CHECK(g.makeMove(Move(5, 4, 0, 4)));  // an Xe Den doc theo cot van hop le
}

TEST(Game_NoMovesAllowedAfterGameEnds) {
    Game g;
    setupMateInOne(g);
    CHECK(g.makeMove(Move(5, 0, 0, 0)));
    CHECK(g.state == Game::RedWins);
    CHECK_FALSE(g.makeMove(Move(9, 3, 9, 4)));
    CHECK_FALSE(g.makeMove(Move(0, 4, 1, 4)));
}

// ---------- Ket thuc van ----------

TEST(Game_CheckmateEndsGameForRed) {
    Game g;
    setupMateInOne(g);
    CHECK(g.makeMove(Move(5, 0, 0, 0)));
    CHECK(g.state == Game::RedWins);
}

TEST(Game_CheckmateEndsGameForBlack) {
    // Guong cua the tren: Den chieu bi Do.
    Game g;
    g.startEmpty(Game::HumanVsHuman, 120.f);
    g.turn = Piece::Black;
    g.board.set(0, 5, B(Piece::General));
    g.board.set(9, 4, R(Piece::General));
    g.board.set(4, 8, B(Piece::Rook));
    g.board.set(8, 0, B(Piece::Rook));
    // Xe Den (4,8) -> (9,8) chieu hang 9; Xe (8,0) khoa hang 8.
    CHECK(g.makeMove(Move(4, 8, 9, 8)));
    CHECK(g.state == Game::BlackWins);
}

TEST(Game_CapturingEnemyGeneralWins) {
    Game g;
    g.startEmpty(Game::HumanVsHuman, 120.f);
    g.board.set(9, 4, R(Piece::General));
    g.board.set(0, 4, B(Piece::General));
    CHECK(g.makeMove(Move(9, 4, 0, 4)));  // hai Tuong doi mat, Do an Tuong Den
    CHECK(g.state == Game::RedWins);
}

TEST(Game_InsufficientMaterialIsDraw) {
    Game g;
    g.startEmpty(Game::HumanVsHuman, 120.f);
    g.board.set(9, 3, R(Piece::General));
    g.board.set(0, 5, B(Piece::General));
    CHECK(g.makeMove(Move(9, 3, 9, 4)));
    CHECK(g.state == Game::Draw);
}

TEST(Game_NotDrawWhileAttackingMaterialRemains) {
    Game g;
    g.startEmpty(Game::HumanVsHuman, 120.f);
    g.board.set(9, 3, R(Piece::General));
    g.board.set(0, 5, B(Piece::General));
    g.board.set(7, 0, R(Piece::Soldier));   // Tot van co kha nang chieu bi
    CHECK(g.makeMove(Move(9, 3, 9, 4)));
    CHECK(g.state == Game::Playing);
}

TEST(Game_ThreefoldRepetitionIsDraw) {
    Game g;
    g.start(Game::HumanVsHuman, 120.f);
    // Moi ben di Ma ra roi ve: vi tri lap lai sau moi 4 nuoc.
    const Move seq[4] = {Move(9, 1, 7, 2), Move(0, 1, 2, 2), Move(7, 2, 9, 1), Move(2, 2, 0, 1)};
    for (int round = 0; round < 2; ++round) {
        for (int i = 0; i < 4; ++i) {
            CHECK(g.state == Game::Playing);
            CHECK(g.makeMove(seq[i]));
        }
    }
    CHECK(g.state == Game::Draw);
}

TEST(Game_TwoRepetitionsIsNotYetDraw) {
    Game g;
    g.start(Game::HumanVsHuman, 120.f);
    const Move seq[4] = {Move(9, 1, 7, 2), Move(0, 1, 2, 2), Move(7, 2, 9, 1), Move(2, 2, 0, 1)};
    for (int i = 0; i < 4; ++i) CHECK(g.makeMove(seq[i]));
    CHECK(g.state == Game::Playing);
}

// ---------- Dong ho ----------

TEST(Game_TickReducesCurrentPlayersTimeOnly) {
    Game g;
    g.start(Game::HumanVsHuman, 120.f);
    g.tick(30.f);
    CHECK_EQ(g.redTime, 90.f);
    CHECK_EQ(g.blackTime, 120.f);
}

TEST(Game_TickIgnoresNonPositiveValues) {
    Game g;
    g.start(Game::HumanVsHuman, 120.f);
    g.tick(0.f);
    g.tick(-5.f);
    CHECK_EQ(g.redTime, 120.f);
}

TEST(Game_TimeoutPassesTurnToOpponent) {
    Game g;
    g.start(Game::HumanVsHuman, 120.f);
    g.tick(121.f);
    CHECK_EQ(g.redTime, 0.f);
    CHECK(g.turn == Piece::Black);
    CHECK_EQ(g.blackTime, 120.f);  // dong ho luot moi dat lai 2 phut
    CHECK(g.state == Game::Playing);
}

TEST(Game_TickDoesNothingAfterGameEnds) {
    Game g;
    setupMateInOne(g);
    g.makeMove(Move(5, 0, 0, 0));
    float t = g.blackTime;
    g.tick(10.f);
    CHECK_EQ(g.blackTime, t);
}

// ---------- Ky hieu & ten trang thai ----------

TEST(Game_NotationForRedCannonCentralMove) {
    CHECK_EQ(Game::notation(Move(7, 1, 7, 4), R(Piece::Cannon), Piece()), std::string("P8-5"));
}

TEST(Game_NotationForwardHorseMove) {
    CHECK_EQ(Game::notation(Move(9, 1, 7, 2), R(Piece::Horse), Piece()), std::string("H8+7"));
    CHECK_EQ(Game::notation(Move(0, 1, 2, 2), B(Piece::Horse), Piece()), std::string("H2+3"));
}

TEST(Game_NotationForwardSoldierUsesStepCount) {
    CHECK_EQ(Game::notation(Move(6, 0, 5, 0), R(Piece::Soldier), Piece()), std::string("S9+1"));
}

TEST(Game_NotationMarksCaptureWithX) {
    std::string plain = Game::notation(Move(5, 0, 5, 8), R(Piece::Rook), Piece());
    std::string capture = Game::notation(Move(5, 0, 5, 8), R(Piece::Rook), B(Piece::Rook));
    CHECK_EQ(capture, plain + "x");
}

TEST(Game_StateNamesAreDefinedForAllStates) {
    for (Game::State s : {Game::Playing, Game::RedWins, Game::BlackWins,
                          Game::RedTimeout, Game::BlackTimeout, Game::Draw})
        CHECK(!Game::stateName(s).empty());
    CHECK_EQ(Game::stateName(Game::Draw), std::string("Hoa"));
}

// ---------- Luu / nap ----------

TEST(Game_SaveAndLoadRoundTrip) {
    TempFile f("xiangqi_test_roundtrip.txt");
    Game g;
    g.start(Game::HumanVsAI, 120.f);
    g.redName = "An Nguyen";   // ten co dau cach -> kiem tra std::quoted
    g.blackName = "May";
    g.saveLabel = "Van thu";
    CHECK(g.makeMove(Move(6, 0, 5, 0)));
    CHECK(g.makeMove(Move(0, 1, 2, 2)));
    g.redTime = 75.5f;
    g.blackTime = 60.25f;
    CHECK(g.save(f.str()));

    Game h;
    CHECK(h.load(f.str()));
    CHECK(h.mode == Game::HumanVsAI);
    CHECK(h.state == g.state);
    CHECK(h.turn == g.turn);
    CHECK_EQ(h.redName, g.redName);
    CHECK_EQ(h.blackName, g.blackName);
    CHECK_EQ(h.saveLabel, g.saveLabel);
    CHECK_EQ(h.redTime, 75.5f);
    CHECK_EQ(h.blackTime, 60.25f);
    CHECK_EQ(h.board.serialize(), g.board.serialize());
    CHECK_EQ((int)h.moves.size(), 2);
    CHECK_EQ(h.log.size(), g.log.size());
    for (size_t i = 0; i < g.log.size(); ++i) CHECK_EQ(h.log[i], g.log[i]);
    CHECK(h.hasLast);
    CHECK(h.lastMove.same(Move(0, 1, 2, 2)));
}

TEST(Game_LoadedGameCanContinue) {
    TempFile f("xiangqi_test_continue.txt");
    Game g;
    g.start(Game::HumanVsHuman, 120.f);
    g.makeMove(Move(6, 0, 5, 0));
    CHECK(g.save(f.str()));
    Game h;
    CHECK(h.load(f.str()));
    CHECK(h.turn == Piece::Black);
    CHECK(h.makeMove(Move(3, 0, 4, 0)));
    CHECK(h.turn == Piece::Red);
}

TEST(Game_LoadFailsForMissingFile) {
    Game g;
    CHECK_FALSE(g.load((fs::temp_directory_path() / "xiangqi_does_not_exist_123.txt").string()));
}

TEST(Game_LoadRejectsWrongHeader) {
    TempFile f("xiangqi_test_badheader.txt");
    { std::ofstream out(f.path); out << "NOT_A_SAVE\n0 0 1 120 120\n"; }
    Game g;
    CHECK_FALSE(g.load(f.str()));
}

TEST(Game_LoadRejectsInvalidFields) {
    TempFile f("xiangqi_test_badfields.txt");
    Game g;
    {   // mode = 7 khong hop le
        std::ofstream out(f.path);
        out << "XIANGQI_OOP_V2\n7 0 1 120 120\n\"a\" \"b\" \"c\"\n" << Board().serialize() << "\n0\n";
    }
    CHECK_FALSE(g.load(f.str()));
    {   // luot di = 0 khong hop le
        std::ofstream out(f.path);
        out << "XIANGQI_OOP_V2\n0 0 0 120 120\n\"a\" \"b\" \"c\"\n" << Board().serialize() << "\n0\n";
    }
    CHECK_FALSE(g.load(f.str()));
}

TEST(Game_LoadRejectsTruncatedBoard) {
    TempFile f("xiangqi_test_truncated.txt");
    { std::ofstream out(f.path); out << "XIANGQI_OOP_V2\n0 0 1 120 120\n\"a\" \"b\" \"c\"\n1 2 3\n0\n"; }
    Game g;
    CHECK_FALSE(g.load(f.str()));
}

TEST(Game_LoadsLegacyV1Format) {
    TempFile f("xiangqi_test_v1.txt");
    { std::ofstream out(f.path); out << "XIANGQI_OOP_V1\n1 0 1 120 120\n" << Board().serialize() << "\n0\n"; }
    Game g;
    CHECK(g.load(f.str()));
    CHECK(g.mode == Game::HumanVsAI);
    CHECK_EQ(g.redName, std::string("Nguoi choi 1"));
    CHECK_EQ(g.blackName, std::string("May"));
}

TEST(Game_SaveHistoryCreatesFile) {
    fs::path dir = saveDirectory() / "history";
    std::set<fs::path> before;
    std::error_code ec;
    if (fs::exists(dir, ec))
        for (auto& e : fs::directory_iterator(dir, ec)) before.insert(e.path());

    Game g;
    g.start(Game::HumanVsHuman, 120.f);
    g.makeMove(Move(6, 0, 5, 0));
    CHECK(g.saveHistory());

    // Chi xoa dung file vua tao de khong dung vao van da luu that cua nguoi dung.
    int created = 0;
    for (auto& e : fs::directory_iterator(dir, ec)) {
        if (before.count(e.path())) continue;
        ++created;
        CHECK(e.path().filename().string().rfind("game_", 0) == 0);
        Game loaded;
        CHECK(loaded.load(e.path().string()));
        CHECK_EQ((int)loaded.moves.size(), 1);
        fs::remove(e.path(), ec);
    }
    CHECK(created >= 1);
}
