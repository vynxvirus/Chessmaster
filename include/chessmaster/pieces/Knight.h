/*
 * Knight
 * Inherits from: Piece
 *
 * Methods and rules to add:
 * - move() for knight-specific movement
 * - getType() returns "Knight"
 */
#ifndef CHESSMASTER_KNIGHT_H
#define CHESSMASTER_KNIGHT_H

#include "../Piece.h"
#include <cstdlib>

using namespace std;

namespace chessmaster {

class Knight : public Piece {
public:
    Knight(const string& color, const Position& position)
        : Piece(color, position) {}

    Knight(const string& color, int row, int column)
        : Piece(color, row, column) {}

    bool move(const Position& destination) override {
        int rowDifference = abs(destination.row - position.row);
        int columnDifference = abs(destination.column - position.column);

        if ((rowDifference == 2 && columnDifference == 1) ||
            (rowDifference == 1 && columnDifference == 2)) {
            position = destination;
            return true;
        }

        return false;
    }

    string getType() const override {
        return "Knight";
    }
};

} // namespace chessmaster

#endif // CHESSMASTER_KNIGHT_H
