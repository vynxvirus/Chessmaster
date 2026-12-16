#ifndef CHESSMASTER_COMPUTERPLAYER_H
#define CHESSMASTER_COMPUTERPLAYER_H

#include "Player.h"
#include <iostream>
#include <cstdlib>
#include <ctime>

using namespace std;

namespace chessmaster {

class ComputerPlayer : public Player {
public:

    // Constructor
    ComputerPlayer(string name, string color)
        : Player(name, color) {
        
        srand(time(0));
    }

    // Get move from computer player
    void makeMove(int& startRow, int& startColumn,
                  int& endRow, int& endColumn) {

        // Generate random starting position
        startRow = rand() % 8;
        startColumn = rand() % 8;

        // Generate random destination position
        endRow = rand() % 8;
        endColumn = rand() % 8;

        cout << getName() << " (Computer - "
             << getColor() << ") is making a move..." << endl;

        cout << "Starting position: "
             << startRow << " " << startColumn << endl;

        cout << "Destination position: "
             << endRow << " " << endColumn << endl;
    }
};

}

#endif // CHESSMASTER_COMPUTERPLAYER_H