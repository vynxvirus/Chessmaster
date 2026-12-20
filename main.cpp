#include "chessmaster/Board.h"

#include <cctype>
#include <iostream>
#include <sstream>
#include <string>

using namespace std;

namespace {

string toLower(string text) {
    for (char& character : text) {
        character = static_cast<char>(tolower(static_cast<unsigned char>(character)));
    }
    return text;
}

bool readCoordinates(istringstream& input, int& startRow, int& startColumn,
                     int& endRow, int& endColumn) {
    if (!(input >> startRow >> startColumn >> endRow >> endColumn)) {
        return false;
    }

    string extra;
    return !(input >> extra);
}

void printHelp() {
    cout << "\nCommands:\n"
         << "  move <startRow> <startColumn> <endRow> <endColumn>\n"
         << "  <startRow> <startColumn> <endRow> <endColumn>\n"
         << "  reset\n"
         << "  help\n"
         << "  quit\n"
         << "\nExample: move 6 0 4 0\n";
}

} // namespace

int main() {
    chessmaster::Board board;
    string currentTurn = "White";

    cout << "Chessmaster - Console Edition\n";
    cout << "Rows and columns are numbered 0 to 7.\n";
    printHelp();

    for (;;) {
        cout << "\n";
        board.displayBoard();
        cout << "\n" << currentTurn << " to move.\n";
        cout << "> ";

        string line;
        if (!getline(cin, line)) {
            cout << "\nExiting Chessmaster.\n";
            break;
        }

        istringstream lineInput(line);
        string first;
        if (!(lineInput >> first)) {
            continue;
        }

        string command = toLower(first);
        if (command == "quit" || command == "exit") {
            string extra;
            if (lineInput >> extra) {
                cout << "Usage: quit\n";
                continue;
            }
            cout << "Exiting Chessmaster.\n";
            break;
        }

        if (command == "help") {
            string extra;
            if (lineInput >> extra) {
                cout << "Usage: help\n";
            } else {
                printHelp();
            }
            continue;
        }

        if (command == "reset") {
            string extra;
            if (lineInput >> extra) {
                cout << "Usage: reset\n";
                continue;
            }
            board.resetBoard();
            currentTurn = "White";
            cout << "Board reset. White to move.\n";
            continue;
        }

        int startRow;
        int startColumn;
        int endRow;
        int endColumn;
        bool hasCoordinates;

        if (command == "move") {
            hasCoordinates = readCoordinates(lineInput, startRow, startColumn,
                                             endRow, endColumn);
        } else {
            istringstream coordinateInput(line);
            hasCoordinates = readCoordinates(coordinateInput, startRow,
                                             startColumn, endRow, endColumn);
        }

        if (!hasCoordinates) {
            cout << "Invalid move. Use: move <startRow> <startColumn> "
                    "<endRow> <endColumn>\n";
            continue;
        }

        chessmaster::Piece* piece = board.getPiece(startRow, startColumn);
        if (piece == nullptr) {
            cout << "No piece at (" << startRow << ", " << startColumn << ").\n";
            continue;
        }

        if (piece->getColor() != currentTurn) {
            cout << "It is " << currentTurn << "'s turn.\n";
            continue;
        }

        if (board.movePiece(startRow, startColumn, endRow, endColumn)) {
            cout << "Move successful.\n";
            currentTurn = (currentTurn == "White") ? "Black" : "White";
        } else {
            cout << "Move failed. That move is not valid for this piece "
                    "or the destination is out of bounds.\n";
        }
    }

    return 0;
}

