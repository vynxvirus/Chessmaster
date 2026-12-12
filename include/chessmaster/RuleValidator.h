#ifndef CHESSMASTER_RULEVALIDATOR_H
#define CHESSMASTER_RULEVALIDATOR_H

#include <vector>
using namespace std;

struct Move {
	int fromRow, fromCol, toRow, toCol;
	char promotion = 0; // 'Q','R','B','N' or 0 (case ignored)
};
struct BoardState {
	char sq[8][8];  // board is 8x8
	bool whiteToMove = true;
	bool wCastleK = true, wCastleQ = true, bCastleK = true, bCastleQ = true;
	int epRow = -1, epCol = -1;
	static BoardState empty();
	static BoardState initial();
};

class RuleValidator {
public:
	static bool isValidMove(const BoardState& s, const Move& m); // is this move legal for the side to move?
	// all legal moves for the piece at (row, col)
	static vector<Move> legalMovesFrom(const BoardState& s, int row, int col);
	// all legal moves for the side to move
	static vector<Move> allLegalMoves(const BoardState& s);

	static bool isInCheck(const BoardState& s, bool white);
	static bool isCheckmate(const BoardState& s);  //side to move is checkmated
	static bool isStalemate(const BoardState& s); //stalemate: side to move has no legal moves and its king is not in check

	static bool checkMove(const BoardState& s, const Move& m) { return isValidMove(s, m); }
	static bool checkCheckmate(const BoardState& s) { return isCheckmate(s); }
	static bool checkDraw(const BoardState& s); // this will check if a draw has occurred (Stalemate or if no more pieces from each side that can checkmate)
	// Returns the position after playing move m (assumed already legal); s is not changed. Handles capture, en passant, castling, promotion, castling rights, the en passant square, and the turn.
	static BoardState applyMove(const BoardState& s, const Move& m);

	static bool isSquareAttacked(const BoardState& s, int row, int col, bool byWhite);

private:
	// true if (r, c) is a valid square on the 8x8 board
	static bool inBounds(int r, int c) { return r >= 0 && r < 8 && c >= 0 && c < 8; }
	// true if p is an uppercase letter, i.e. a white piece
	static bool isWhitePiece(char p) { return p >= 'A' && p <= 'Z'; }
	// true if p is a lowercase letter, i.e. a black piece
	static bool isBlackPiece(char p) { return p >= 'a' && p <= 'z'; }
	// Adds every move the piece at (r, c) could make by its movement rules alone to out. Does not check whether the move leaves its own king in check.
	static void pseudoMoves(const BoardState& s, int r, int c, vector<Move>& out);
};
#endif //CHESSMASTER_RULE_VALIDATOR_H
