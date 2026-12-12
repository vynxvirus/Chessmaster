/*
 * Game
 *
 * Attributes:
 * - Board board
 * - Player player1
 * - Player player2
 * - String currentTurn
 *
 * Methods to add:
 * - startGame()
 * - makeMove()
 * - checkWinner()
 */
#ifndef CHESSMASTER_GAME_H
#define CHESSMASTER_GAME_H

#include "Board.h"
#include "Player.h"
#include <iostream>
#include <string>

using namespace std;

namespace chessmaster {

    class Game {
    private:
        Board board;
        Player player1;
        Player player2;
        string currentTurn;

    public:

        // Constructor
        Game()
            : player1("Player 1", "White"),
            player2("Player 2", "Black") {
            currentTurn = "White";
        }

        // Start Game
        void startGame() {
            cout << "Welcome to Chess Master!" << endl;

            board.resetBoard();
            currentTurn = "White";

            board.displayBoard();
        }

        // Make Move
        bool makeMove(int startRow, int startColumn,
            int endRow, int endColumn) {

            Piece* piece = board.getPiece(startRow, startColumn);

            if (piece == nullptr) {
                cout << "No piece at starting position!" << endl;
                return false;
            }

            if (piece->getColor() != currentTurn) {
                cout << "Wrong player's turn!" << endl;
                return false;
            }

            if (board.movePiece(startRow, startColumn,
                endRow, endColumn)) {

                currentTurn = (currentTurn == "White")
                    ? "Black" : "White";

                return true;
            }

            cout << "Invalid move!" << endl;
            return false;
        }

        // Check Winner
        void checkWinner() {
            cout << "Winner checking will be implemented later."
                << endl;
        }

    };

}

#endif