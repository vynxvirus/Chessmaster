/*
 * Queen
 * Inherits from: Piece
 *
 * Methods and rules to add:
 * - move() for queen-specific movement
 * - getType() returns "Queen"
 */
#ifndef CHESSMASTER_QUEEN_H
#define CHESSMASTER_QUEEN_H

#include "../Piece.h"
#include <cstdlib>

using namespace std;

namespace chessmaster {

class Queen : public Piece {
public:
    Queen(const string& color, const Position& position)
        : Piece(color, position) {}

    Queen(const string& color, int row, int column)
        : Piece(color, row, column) {}

    bool move(const Position& destination) override {
        int rowDifference = abs(destination.row - position.row);
        int columnDifference = abs(destination.column - position.column);

        bool straightMove =
            position.row == destination.row &&
            position.column != destination.column;
        if (!straightMove) {
            straightMove =
                position.column == destination.column &&
                position.row != destination.row;
        }

        if (straightMove || (rowDifference > 0 && rowDifference == columnDifference)) {
            position = destination;
            return true;
        }

        return false;
    }

    string getType() const override {
        return "Queen";
    }
};

} // namespace chessmaster

#endif // CHESSMASTER_QUEEN_H
