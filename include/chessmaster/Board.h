#ifndef CHESSMASTER_BOARD_H
#define CHESSMASTER_BOARD_H

#include "Piece.h"
#include "pieces/Bishop.h"
#include "pieces/King.h"
#include "pieces/Knight.h"
#include "pieces/Pawn.h"
#include "pieces/Queen.h"
#include "pieces/Rook.h"

#include <cctype>
#include <iostream>

using namespace std;

namespace chessmaster {

class Board {
private:
    Piece* pieces[8][8];

    bool isInsideBoard(int row, int column) const {
        return row >= 0 && row < 8 && column >= 0 && column < 8;
    }

    void clearBoard() {
        for (int row = 0; row < 8; row++) {
            for (int column = 0; column < 8; column++) {
                delete pieces[row][column];
                pieces[row][column] = nullptr;
            }
        }
    }

public:
    Board() {
        for (int row = 0; row < 8; row++) {
            for (int column = 0; column < 8; column++) {
                pieces[row][column] = nullptr;
            }
        }
        resetBoard();
    }

    ~Board() {
        clearBoard();
    }

    Board(const Board&) = delete;
    Board& operator=(const Board&) = delete;

    Piece* getPiece(int row, int column) const {
        if (!isInsideBoard(row, column)) {
            return nullptr;
        }
        return pieces[row][column];
    }

    void resetBoard() {
        clearBoard();

        for (int column = 0; column < 8; column++) {
            pieces[1][column] = new Pawn("Black", 1, column);
            pieces[6][column] = new Pawn("White", 6, column);
        }

        pieces[0][0] = new Rook("Black", 0, 0);
        pieces[0][7] = new Rook("Black", 0, 7);
        pieces[7][0] = new Rook("White", 7, 0);
        pieces[7][7] = new Rook("White", 7, 7);

        pieces[0][1] = new Knight("Black", 0, 1);
        pieces[0][6] = new Knight("Black", 0, 6);
        pieces[7][1] = new Knight("White", 7, 1);
        pieces[7][6] = new Knight("White", 7, 6);

        pieces[0][2] = new Bishop("Black", 0, 2);
        pieces[0][5] = new Bishop("Black", 0, 5);
        pieces[7][2] = new Bishop("White", 7, 2);
        pieces[7][5] = new Bishop("White", 7, 5);

        pieces[0][3] = new Queen("Black", 0, 3);
        pieces[7][3] = new Queen("White", 7, 3);

        pieces[0][4] = new King("Black", 0, 4);
        pieces[7][4] = new King("White", 7, 4);
    }

    void displayBoard() const {
        cout << "  ";
        for (int column = 0; column < 8; column++) {
            cout << " " << column << " ";
        }
        cout << "\n";

        for (int row = 0; row < 8; row++) {
            cout << row << " ";
            for (int column = 0; column < 8; column++) {
                Piece* piece = pieces[row][column];

                if (piece == nullptr) {
                    cout << " . ";
                } else {
                    char symbol = '.';
                    string type = piece->getType();

                    if (type == "Pawn") symbol = 'P';
                    else if (type == "Rook") symbol = 'R';
                    else if (type == "Knight") symbol = 'N';
                    else if (type == "Bishop") symbol = 'B';
                    else if (type == "Queen") symbol = 'Q';
                    else if (type == "King") symbol = 'K';

                    if (piece->getColor() == "Black") {
                        symbol = char(tolower(symbol));
                    }
                    cout << " " << symbol << " ";
                }
            }
            cout << "\n";
        }
    }

    bool movePiece(int startRow, int startColumn, int endRow, int endColumn) {
        if (!isInsideBoard(startRow, startColumn) ||
            !isInsideBoard(endRow, endColumn)) {
            return false;
        }

        Piece* piece = pieces[startRow][startColumn];
        if (piece == nullptr) {
            return false;
        }

        Piece* destinationPiece = pieces[endRow][endColumn];
        if (destinationPiece != nullptr &&
            destinationPiece->getColor() == piece->getColor()) {
            return false;
        }

        if (!piece->move(Position{endRow, endColumn})) {
            return false;
        }

        delete destinationPiece;
        pieces[startRow][startColumn] = nullptr;
        pieces[endRow][endColumn] = piece;
        return true;
    }
};

} // namespace chessmaster

#endif // CHESSMASTER_BOARD_H
