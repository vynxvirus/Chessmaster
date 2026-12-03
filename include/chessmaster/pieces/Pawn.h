#ifndef CHESSMASTER_PAWN_H
#define CHESSMASTER_PAWN_H

#include "../Piece.h"
#include <cstdlib>

using namespace std;

namespace chessmaster {

class Pawn : public Piece {
public:
    Pawn(const string& color, const Position& position)
        : Piece(color, position) {}

    Pawn(const string& color, int row, int column)
        : Piece(color, row, column) {}

    bool move(const Position& destination) override {
        int direction = (getColor() == "White") ? -1 : 1;
        int rowDifference = destination.row - position.row;
        int columnDifference = destination.column - position.column;

        if (columnDifference == 0 &&
            rowDifference == direction) {
            position = destination;
            return true;
        }

        int startingRow = (getColor() == "White") ? 6 : 1;
        if (position.row == startingRow &&
            columnDifference == 0 &&
            rowDifference == 2 * direction) {
            position = destination;
            return true;
        }

        return false;
    }

    string getType() const override {
        return "Pawn";
    }
};

} // namespace chessmaster

#endif // CHESSMASTER_PAWN_H
