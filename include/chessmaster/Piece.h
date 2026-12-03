#ifndef CHESSMASTER_PIECE_H
#define CHESSMASTER_PIECE_H

#include <string>

using namespace std;

namespace chessmaster {

struct Position {
    int row = 0;
    int column = 0;

    bool operator==(const Position& other) const {
        return row == other.row && column == other.column;
    }

    bool operator!=(const Position& other) const {
        return !(*this == other);
    }
};

class Piece {
public:
    Piece() = default;

    Piece(const string& pieceColor, const Position& piecePosition)
        : color(pieceColor), position(piecePosition) {}

    Piece(const string& pieceColor, int row, int column)
        : color(pieceColor), position{row, column} {}

    virtual ~Piece() = default;

    virtual bool move(const Position& destination) = 0;
    virtual string getType() const = 0;

    const string& getColor() const {
        return color;
    }

    void setColor(const string& pieceColor) {
        color = pieceColor;
    }

    const Position& getPosition() const {
        return position;
    }

    void setPosition(const Position& newPosition) {
        position = newPosition;
    }

    void setPosition(int row, int column) {
        position = {row, column};
    }

protected:
    string color;
    Position position;
};

} // namespace chessmaster

#endif // CHESSMASTER_PIECE_H
