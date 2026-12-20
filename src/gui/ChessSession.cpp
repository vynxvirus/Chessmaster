#include "ChessSession.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace gui {
namespace {

char upperChar(char c) {
    return static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
}

bool isWhitePiece(char c) { return c >= 'A' && c <= 'Z'; }

std::string squareName(int row, int col) {
    std::string s;
    s.push_back(static_cast<char>('a' + col));
    s.push_back(static_cast<char>('8' - row));
    return s;
}

int captureSortRank(char c) {
    switch (upperChar(c)) {
        case 'Q': return 5;
        case 'R': return 4;
        case 'B': return 3;
        case 'N': return 2;
        case 'P': return 1;
        default:  return 0;
    }
}

std::string sanitizeName(const std::string& raw, const std::string& fallback) {
    std::size_t start = raw.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return fallback;
    std::size_t end = raw.find_last_not_of(" \t\r\n");
    return raw.substr(start, end - start + 1);
}

} // namespace

ChessSession::ChessSession()
    : timeInfo_(timeConfig(TimePreset::Rapid)),
      state_(BoardState::initial()),
      rng_(std::random_device{}()) {
    whitePlayer_ = std::make_unique<chessmaster::HumanPlayer>("Player 1", "White");
    blackPlayer_ = std::make_unique<chessmaster::HumanPlayer>("Player 2", "Black");
}

TimeControlConfig ChessSession::timeConfig(TimePreset preset) {
    switch (preset) {
        case TimePreset::Bullet:  return {preset, "Bullet",  "1+0",  60.0,  0.0, false};
        case TimePreset::Blitz:   return {preset, "Blitz",   "3+2",  180.0, 2.0, false};
        case TimePreset::Rapid:   return {preset, "Rapid",   "10+0", 600.0, 0.0, false};
        case TimePreset::Untimed: return {preset, "Untimed", "No limit", 0.0, 0.0, true};
    }
    return {TimePreset::Rapid, "Rapid", "10+0", 600.0, 0.0, false};
}

std::string ChessSession::formatClock(double seconds, bool untimed) {
    if (untimed) return "Unlimited";
    if (seconds < 0.0) seconds = 0.0;
    int total = static_cast<int>(std::ceil(seconds));
    int mins = total / 60;
    int secs = total % 60;
    std::ostringstream os;
    os << std::setw(2) << std::setfill('0') << mins << ":"
       << std::setw(2) << std::setfill('0') << secs;
    return os.str();
}

int ChessSession::pieceValue(char p) {
    switch (upperChar(p)) {
        case 'P': return 1;
        case 'N': return 3;
        case 'B': return 3;
        case 'R': return 5;
        case 'Q': return 9;
        default:  return 0;
    }
}

void ChessSession::startNewGame(const GameConfig& config) {
    config_ = config;
    timeInfo_ = timeConfig(config_.timePreset);
    state_ = BoardState::initial();
    history_.clear();
    lastMove_.reset();
    outcome_ = GameOutcome::Ongoing;
    winnerIsWhite_ = true;

    whiteTime_ = timeInfo_.initialSeconds;
    blackTime_ = timeInfo_.initialSeconds;
    elapsedTime_ = 0.0;
    clocksStarted_ = false;
    aiTimer_ = 0.0;

    std::string p1 = sanitizeName(config_.player1Name, "Player 1");
    std::string p2 = sanitizeName(config_.player2Name, "Player 2");

    bool p1White = true;
    if (config_.sideChoice == SideChoice::Black) {
        p1White = false;
    } else if (config_.sideChoice == SideChoice::Random) {
        std::uniform_int_distribution<int> coin(0, 1);
        p1White = (coin(rng_) == 0);
    }

    if (config_.mode == GameMode::HumanVsComputer) {
        humanPlaysBlack_ = !p1White;
        if (p1White) {
            whitePlayer_ = std::make_unique<chessmaster::HumanPlayer>(p1, "White");
            blackPlayer_ = std::make_unique<chessmaster::ComputerPlayer>("Computer", "Black");
        } else {
            whitePlayer_ = std::make_unique<chessmaster::ComputerPlayer>("Computer", "White");
            blackPlayer_ = std::make_unique<chessmaster::HumanPlayer>(p1, "Black");
        }
    } else {
        humanPlaysBlack_ = !p1White;
        if (p1White) {
            whitePlayer_ = std::make_unique<chessmaster::HumanPlayer>(p1, "White");
            blackPlayer_ = std::make_unique<chessmaster::HumanPlayer>(p2, "Black");
        } else {
            whitePlayer_ = std::make_unique<chessmaster::HumanPlayer>(p2, "White");
            blackPlayer_ = std::make_unique<chessmaster::HumanPlayer>(p1, "Black");
        }
    }

    syncBoardFromState();
}

void ChessSession::syncBoardFromState() {
    // Keep the OOP Board class synchronized for display/inspection compatibility.
    // Board itself owns Piece* objects and starts from the initial position.
    board_.resetBoard();
    for (const MoveEntry& entry : history_) {
        board_.movePiece(entry.move.fromRow, entry.move.fromCol,
                         entry.move.toRow, entry.move.toCol);
    }
}

bool ChessSession::isHumanTurn() const {
    if (config_.mode == GameMode::HumanVsHuman) return true;
    return state_.whiteToMove ? !humanPlaysBlack_ : humanPlaysBlack_;
}

bool ChessSession::isComputerTurn() const {
    return !isHumanTurn();
}

void ChessSession::update(double dtSeconds) {
    if (isGameOver()) return;

    if (clocksStarted_) {
        elapsedTime_ += dtSeconds;
        if (!timeInfo_.untimed) {
            if (state_.whiteToMove) {
                whiteTime_ -= dtSeconds;
                if (whiteTime_ <= 0.0) {
                    whiteTime_ = 0.0;
                    outcome_ = GameOutcome::Timeout;
                    winnerIsWhite_ = false;
                    return;
                }
            } else {
                blackTime_ -= dtSeconds;
                if (blackTime_ <= 0.0) {
                    blackTime_ = 0.0;
                    outcome_ = GameOutcome::Timeout;
                    winnerIsWhite_ = true;
                    return;
                }
            }
        }
    }

    if (isComputerTurn()) {
        aiTimer_ += dtSeconds;
        if (aiTimer_ >= aiDelay_) {
            aiTimer_ = 0.0;
            Move m = pickComputerMove();
            if (m.fromRow >= 0) {
                commitMove(m);
            } else {
                evaluateEndCondition();
            }
        }
    }
}

std::vector<Move> ChessSession::legalMovesFrom(int row, int col) const {
    if (isGameOver() || !isHumanTurn()) return {};
    return RuleValidator::legalMovesFrom(state_, row, col);
}

bool ChessSession::requiresPromotion(const Move& move) const {
    if (move.fromRow < 0 || move.fromRow >= 8 || move.fromCol < 0 || move.fromCol >= 8)
        return false;
    char p = state_.sq[move.fromRow][move.fromCol];
    return upperChar(p) == 'P' && (move.toRow == 0 || move.toRow == 7);
}

bool ChessSession::tryApplyHumanMove(const Move& move, char promotion) {
    if (isGameOver() || !isHumanTurn()) return false;
    Move finalMove = move;
    finalMove.promotion = promotion;
    if (!RuleValidator::isValidMove(state_, finalMove)) return false;
    commitMove(finalMove);
    return true;
}

void ChessSession::commitMove(const Move& move) {
    MoveEntry entry;
    entry.move = move;
    entry.byWhite = state_.whiteToMove;
    entry.stateBefore = state_;
    entry.whiteTimeBefore = whiteTime_;
    entry.blackTimeBefore = blackTime_;

    char moving = state_.sq[move.fromRow][move.fromCol];
    char target = state_.sq[move.toRow][move.toCol];

    // En passant capture detection
    if (upperChar(moving) == 'P' && move.fromCol != move.toCol && target == '.' &&
        move.toRow == state_.epRow && move.toCol == state_.epCol) {
        entry.captured = state_.sq[move.fromRow][move.toCol];
    } else {
        entry.captured = target;
    }

    BoardState next = RuleValidator::applyMove(state_, move);
    entry.san = buildSan(state_, move, next, entry.captured);

    // Apply increment to the player who just moved (if timed)
    if (!timeInfo_.untimed && clocksStarted_) {
        if (entry.byWhite) whiteTime_ += timeInfo_.incrementSeconds;
        else blackTime_ += timeInfo_.incrementSeconds;
    }

    clocksStarted_ = true;
    state_ = next;
    history_.push_back(entry);
    lastMove_ = move;
    aiTimer_ = 0.0;

    board_.movePiece(move.fromRow, move.fromCol, move.toRow, move.toCol);
    evaluateEndCondition();
}

std::string ChessSession::buildSan(const BoardState& before, const Move& move,
                                   const BoardState& after, char capturedChar) const {
    char piece = before.sq[move.fromRow][move.fromCol];
    char kind = upperChar(piece);
    bool isCapture = (capturedChar != '.');

    std::string s;
    if (kind == 'K' && std::abs(move.toCol - move.fromCol) == 2) {
        s = (move.toCol == 6) ? "O-O" : "O-O-O";
    } else {
        if (kind != 'P') {
            s.push_back(kind);
        } else if (isCapture) {
            s.push_back(static_cast<char>('a' + move.fromCol));
        }
        if (isCapture) s.push_back('x');
        s += squareName(move.toRow, move.toCol);
        if (kind == 'P' && (move.toRow == 0 || move.toRow == 7)) {
            char promo = upperChar(move.promotion ? move.promotion : 'Q');
            s.push_back('=');
            s.push_back(promo);
        }
    }

    if (RuleValidator::isCheckmate(after)) {
        s.push_back('#');
    } else if (RuleValidator::isInCheck(after, after.whiteToMove)) {
        s.push_back('+');
    }
    return s;
}

void ChessSession::evaluateEndCondition() {
    if (RuleValidator::isCheckmate(state_)) {
        outcome_ = GameOutcome::Checkmate;
        winnerIsWhite_ = !state_.whiteToMove; // Side to move got checkmated
    } else if (RuleValidator::isStalemate(state_)) {
        outcome_ = GameOutcome::Stalemate;
    } else if (RuleValidator::checkDraw(state_)) {
        outcome_ = GameOutcome::DrawInsufficient;
    } else {
        outcome_ = GameOutcome::Ongoing;
    }
}

bool ChessSession::undoLastMove() {
    if (history_.empty()) return false;

    int pliesToUndo = 1;
    if (config_.mode == GameMode::HumanVsComputer) {
        // Undo back to the human's turn so the AI doesn't immediately replay.
        if (isHumanTurn() && history_.size() >= 2) {
            pliesToUndo = 2;
        } else if (isComputerTurn()) {
            pliesToUndo = 1;
        } else {
            return false;
        }
    }

    for (int i = 0; i < pliesToUndo && !history_.empty(); ++i) {
        MoveEntry entry = history_.back();
        history_.pop_back();
        state_ = entry.stateBefore;
        whiteTime_ = entry.whiteTimeBefore;
        blackTime_ = entry.blackTimeBefore;
    }

    if (history_.empty()) {
        lastMove_.reset();
        clocksStarted_ = false;
    } else {
        lastMove_ = history_.back().move;
    }

    outcome_ = GameOutcome::Ongoing;
    aiTimer_ = 0.0;
    syncBoardFromState();
    return true;
}

void ChessSession::resignCurrentPlayer() {
    if (isGameOver()) return;
    outcome_ = GameOutcome::Resignation;
    winnerIsWhite_ = !state_.whiteToMove;
}

void ChessSession::acceptDraw() {
    if (isGameOver()) return;
    outcome_ = GameOutcome::DrawAgreement;
}

bool ChessSession::whiteInCheck() const {
    return RuleValidator::isInCheck(state_, true);
}

bool ChessSession::blackInCheck() const {
    return RuleValidator::isInCheck(state_, false);
}

std::optional<std::pair<int, int>> ChessSession::findKing(bool white) const {
    char target = white ? 'K' : 'k';
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            if (state_.sq[r][c] == target) return std::make_pair(r, c);
        }
    }
    return std::nullopt;
}

std::vector<char> ChessSession::capturedByWhite() const {
    std::vector<char> list;
    for (const auto& entry : history_) {
        if (entry.byWhite && entry.captured != '.') {
            list.push_back(entry.captured);
        }
    }
    std::sort(list.begin(), list.end(), [](char a, char b) {
        return captureSortRank(a) > captureSortRank(b);
    });
    return list;
}

std::vector<char> ChessSession::capturedByBlack() const {
    std::vector<char> list;
    for (const auto& entry : history_) {
        if (!entry.byWhite && entry.captured != '.') {
            list.push_back(entry.captured);
        }
    }
    std::sort(list.begin(), list.end(), [](char a, char b) {
        return captureSortRank(a) > captureSortRank(b);
    });
    return list;
}

int ChessSession::materialBalanceWhite() const {
    int total = 0;
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            char p = state_.sq[r][c];
            if (p == '.') continue;
            int val = pieceValue(p);
            total += isWhitePiece(p) ? val : -val;
        }
    }
    return total;
}

bool ChessSession::isDrawOutcome() const {
    return outcome_ == GameOutcome::Stalemate ||
           outcome_ == GameOutcome::DrawInsufficient ||
           outcome_ == GameOutcome::DrawAgreement;
}

std::string ChessSession::outcomeTitle() const {
    switch (outcome_) {
        case GameOutcome::Checkmate:        return "CHECKMATE!";
        case GameOutcome::Stalemate:        return "STALEMATE";
        case GameOutcome::DrawInsufficient: return "DRAW";
        case GameOutcome::DrawAgreement:    return "DRAW";
        case GameOutcome::Resignation:      return "RESIGNATION";
        case GameOutcome::Timeout:          return "TIME OUT!";
        case GameOutcome::Ongoing:          return "";
    }
    return "";
}

std::string ChessSession::outcomeSubtitle() const {
    if (outcome_ == GameOutcome::Stalemate) return "No legal moves remaining";
    if (outcome_ == GameOutcome::DrawInsufficient) return "Insufficient material";
    if (outcome_ == GameOutcome::DrawAgreement) return "Draw by mutual agreement";
    if (outcome_ == GameOutcome::Ongoing) return "";

    std::string side = winnerIsWhite_ ? "White" : "Black";
    std::string name = winnerIsWhite_ ? whitePlayer_->getName() : blackPlayer_->getName();
    return side + " Wins  -  " + name;
}

Move ChessSession::pickComputerMove() {
    auto moves = RuleValidator::allLegalMoves(state_);
    if (moves.empty()) return {-1, -1, -1, -1, 0};

    // Lightweight scoring: prefers checkmate, captures, promotions, checks, and center squares.
    int bestScore = -100000;
    std::vector<Move> bestMoves;
    bool aiWhite = state_.whiteToMove;

    for (Move m : moves) {
        char piece = state_.sq[m.fromRow][m.fromCol];
        char target = state_.sq[m.toRow][m.toCol];
        if (upperChar(piece) == 'P' && (m.toRow == 0 || m.toRow == 7)) {
            m.promotion = 'Q';
        }

        int score = 0;
        if (target != '.') {
            score += pieceValue(target) * 10 - pieceValue(piece);
        }
        if (m.promotion == 'Q') score += 80;

        // Center control bonus
        double centerDist = std::abs(m.toRow - 3.5) + std::abs(m.toCol - 3.5);
        score += static_cast<int>((7.0 - centerDist));

        BoardState next = RuleValidator::applyMove(state_, m);
        if (RuleValidator::isCheckmate(next)) {
            score += 10000;
        } else if (RuleValidator::isInCheck(next, !aiWhite)) {
            score += 12;
        } else if (RuleValidator::isSquareAttacked(next, m.toRow, m.toCol, !aiWhite)) {
            score -= pieceValue(piece) * 4;
        }

        if (score > bestScore) {
            bestScore = score;
            bestMoves.clear();
            bestMoves.push_back(m);
        } else if (score == bestScore) {
            bestMoves.push_back(m);
        }
    }

    std::uniform_int_distribution<std::size_t> dist(0, bestMoves.size() - 1);
    return bestMoves[dist(rng_)];
}

} // namespace gui
