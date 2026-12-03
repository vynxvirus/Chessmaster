/*
 * Rook
 * Inherits from: Piece
 *
 * Methods and rules to add:
 * - move() for rook-specific movement
 * - getType() returns "Rook"
 */
#ifndef CHESSMASTER_ROOK_H
#define CHESSMASTER_ROOK_H

#include "../Piece.h"
#include <cstdlib>

using namespace std;

namespace chessmaster {

class Rook : public Piece {
public:
    Rook(const string& color, const Position& position)
        : Piece(color, position) {}

    Rook(const string& color, int row, int column)
        : Piece(color, row, column) {}

    bool move(const Position& destination) override {
        if (position.row == destination.row &&
            position.column != destination.column) {
            position = destination;
            return true;
        }

        if (position.column == destination.column &&
            position.row != destination.row) {
            position = destination;
            return true;
        }

        return false;
    }

    string getType() const override {
        return "Rook";
    }
};

} // namespace chessmaster

#endif // CHESSMASTER_ROOK_H
