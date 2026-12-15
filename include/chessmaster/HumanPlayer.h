/*
 * HumanPlayer
 *
 * Inherits from: Player
 *
 * Methods to add:
 * - makeMove()
 */
#ifndef CHESSMASTER_HUMANPLAYER_H
#define CHESSMASTER_HUMANPLAYER_H

#include "Player.h"
#include "Board.h"

namespace chessmaster {

    class HumanPlayer : public Player {

    public:

        // Constructor
        HumanPlayer(string name, string color)
            : Player(name, color) {
        }

        // Make a move on the chess board
        bool makeMove(Board& board,
            int startRow, int startColumn,
            int endRow, int endColumn) {

            return board.movePiece(
                startRow, startColumn,
                endRow, endColumn
            );
        }

    };

}

#endif