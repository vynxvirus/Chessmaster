/*
 * Player
 *
 * Attributes:
 * - String name
 * - String color
 *
 * Methods to add:
 * - makeMove()
 */
#ifndef CHESSMASTER_PLAYER_H
#define CHESSMASTER_PLAYER_H

#include <string>
using namespace std;

namespace chessmaster {

    class Player {
    private:
        string name;
        string color;

    public:
        Player(string playerName, string playerColor) {
            name = playerName;
            color = playerColor;
        }

        string getName() const {
            return name;
        }

        string getColor() const {
            return color;
        }
    };

}

#endif