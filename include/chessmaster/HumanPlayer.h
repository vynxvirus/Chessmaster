#ifndef CHESSMASTER_HUMANPLAYER_H
#define CHESSMASTER_HUMANPLAYER_H

#include "Player.h"
#include <iostream>
using namespace std;

namespace chessmaster {

class HumanPlayer : public Player {
public:

    // Constructor
    HumanPlayer(string name, string color)
        : Player(name, color) {
    }

    // Get move from human player
    void makeMove(int& startRow, int& startColumn,
                  int& endRow, int& endColumn) {

        cout << getName() << " (" << getColor()
             << "), enter your move:" << endl;

        cout << "Enter starting row and column: ";
        cin >> startRow >> startColumn;

        cout << "Enter destination row and column: ";
        cin >> endRow >> endColumn;
    }
};

}

#endif // CHESSMASTER_HUMANPLAYER_H