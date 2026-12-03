/*
 * King
 * Inherits from: Piece
 *
 * Methods and rules to add:
 * - move() for king-specific movement
 * - getType() returns "King"
 */
#ifndef CHESSMASTER_KING_H
#define CHESSMASTER_KING_H

#include "../Piece.h"
#include <cstdlib>

using namespace std;

namespace chessmaster {

class King : public Piece {
public:
    King(const string& color, const Position& position)
        : Piece(color, position) {}

    King(const string& color, int row, int column)
        : Piece(color, row, column) {}

    bool move(const Position& destination) override {
        int rowDifference = abs(destination.row - position.row);
        int columnDifference = abs(destination.column - position.column);

        if (rowDifference <= 1 && columnDifference <= 1 &&
            (rowDifference > 0 || columnDifference > 0)) {
            position = destination;
            return true;
        }

        return false;
    }

    string getType() const override {
        return "King";
    }
};

} // namespace chessmaster

#endif // CHESSMASTER_KING_H
