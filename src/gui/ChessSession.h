#ifndef CHESSMASTER_GUI_CHESS_SESSION_H
#define CHESSMASTER_GUI_CHESS_SESSION_H

#include "chessmaster/Board.h"
#include "chessmaster/ComputerPlayer.h"
#include "chessmaster/HumanPlayer.h"
#include "chessmaster/Player.h"
#include "chessmaster/RuleValidator.h"

#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace gui {

enum class GameMode { HumanVsHuman, HumanVsComputer };
enum class SideChoice { White, Random, Black };
enum class TimePreset { Bullet, Blitz, Rapid, Untimed };

enum class GameOutcome {
    Ongoing,
    Checkmate,
    Stalemate,
    DrawInsufficient,
    DrawAgreement,
    Resignation,
    Timeout
};

struct TimeControlConfig {
    TimePreset preset;
    std::string label;
    std::string subLabel;
    double initialSeconds;
    double incrementSeconds;
    bool untimed;
};

struct MoveEntry {
    Move move;
    std::string san;
    bool byWhite = true;
    char captured = '.'; // Uppercase/lowercase piece actually captured
    BoardState stateBefore;
    double whiteTimeBefore = 0.0;
    double blackTimeBefore = 0.0;
};

struct GameConfig {
    GameMode mode = GameMode::HumanVsHuman;
    std::string player1Name = "Player 1";
    std::string player2Name = "Player 2";
    SideChoice sideChoice = SideChoice::White;
    TimePreset timePreset = TimePreset::Rapid;
};

class ChessSession {
public:
    ChessSession();

    static TimeControlConfig timeConfig(TimePreset preset);
    static std::string formatClock(double seconds, bool untimed);
    static int pieceValue(char p);

    void startNewGame(const GameConfig& config);
    void update(double dtSeconds); // Updates clocks & non-blocking AI turn

    bool isHumanTurn() const;
    bool isComputerTurn() const;
    bool isGameOver() const { return outcome_ != GameOutcome::Ongoing; }
    bool isWhiteToMove() const { return state_.whiteToMove; }
    bool isComputerThinking() const { return isComputerTurn() && !isGameOver(); }

    std::vector<Move> legalMovesFrom(int row, int col) const;
    bool requiresPromotion(const Move& move) const;
    bool tryApplyHumanMove(const Move& move, char promotion = 0);

    bool undoLastMove();
    void resignCurrentPlayer();
    void acceptDraw();

    // Accessors
    const BoardState& state() const { return state_; }
    const chessmaster::Board& board() const { return board_; }
    const chessmaster::Player& whitePlayer() const { return *whitePlayer_; }
    const chessmaster::Player& blackPlayer() const { return *blackPlayer_; }
    const GameConfig& config() const { return config_; }
    const TimeControlConfig& timeInfo() const { return timeInfo_; }
    const std::vector<MoveEntry>& history() const { return history_; }
    const std::optional<Move>& lastMove() const { return lastMove_; }

    double whiteTime() const { return whiteTime_; }
    double blackTime() const { return blackTime_; }
    double elapsedTime() const { return elapsedTime_; }

    bool whiteInCheck() const;
    bool blackInCheck() const;
    std::optional<std::pair<int, int>> findKing(bool white) const;

    // Pieces captured BY White (black lowercase chars) and BY Black (white uppercase chars)
    std::vector<char> capturedByWhite() const;
    std::vector<char> capturedByBlack() const;
    int materialBalanceWhite() const; // >0 means White is ahead

    GameOutcome outcome() const { return outcome_; }
    std::string outcomeTitle() const;
    std::string outcomeSubtitle() const;
    bool winnerIsWhite() const { return winnerIsWhite_; }
    bool isDrawOutcome() const;
    bool flippedDefault() const { return humanPlaysBlack_; }

private:
    void syncBoardFromState();
    void commitMove(const Move& move);
    std::string buildSan(const BoardState& before, const Move& move,
                         const BoardState& after, char capturedChar) const;
    void evaluateEndCondition();
    Move pickComputerMove();

    GameConfig config_;
    TimeControlConfig timeInfo_;
    BoardState state_;
    chessmaster::Board board_;

    std::unique_ptr<chessmaster::Player> whitePlayer_;
    std::unique_ptr<chessmaster::Player> blackPlayer_;
    bool humanPlaysBlack_ = false;

    std::vector<MoveEntry> history_;
    std::optional<Move> lastMove_;

    double whiteTime_ = 600.0;
    double blackTime_ = 600.0;
    double elapsedTime_ = 0.0;
    double aiTimer_ = 0.0;
    double aiDelay_ = 0.45;
    bool clocksStarted_ = false;

    GameOutcome outcome_ = GameOutcome::Ongoing;
    bool winnerIsWhite_ = true;

    std::mt19937 rng_;
};

} // namespace gui

#endif // CHESSMASTER_GUI_CHESS_SESSION_H
