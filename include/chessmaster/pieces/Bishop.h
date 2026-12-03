/*
 * Bishop
 * Inherits from: Piece
 *
 * Methods and rules to add:
 * - move() for bishop-specific movement
 * - getType() returns "Bishop"
 */
#ifndef CHESSMASTER_BISHOP_H
#define CHESSMASTER_BISHOP_H

#include "../Piece.h"
#include <cstdlib>

using namespace std;

namespace chessmaster {

class Bishop : public Piece {
public:
    Bishop(const string& color, const Position& position)
        : Piece(color, position) {}

    Bishop(const string& color, int row, int column)
        : Piece(color, row, column) {}

    bool move(const Position& destination) override {
        int rowDifference = abs(destination.row - position.row);
        int columnDifference = abs(destination.column - position.column);

        if (rowDifference > 0 && rowDifference == columnDifference) {
            position = destination;
            return true;
        }

        return false;
    }

    string getType() const override {
        return "Bishop";
    }
};

} // namespace chessmaster

#endif // CHESSMASTER_BISHOP_H
