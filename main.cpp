
#include"raylib.h"
const int SQ = 80;
const int BOARD = SQ * 8;

int main()
{
    InitWindow(BOARD, BOARD, "Chess Board");
    SetTargetFPS(60);

    const Color LIGHT = {240, 217, 181, 255};
    const Color DARK  = {181, 136, 99, 255};

    while (!WindowShouldClose())
    {
        BeginDrawing();

        ClearBackground(RAYWHITE);

        // Draw 8x8 chessboard
        for (int row = 0; row < 8; row++)
        {
            for (int col = 0; col < 8; col++)
            {
                Color squareColor;

                if ((row + col) % 2 == 0)
                    squareColor = LIGHT;
                else
                    squareColor = DARK;

                DrawRectangle(
                    col * SQ,
                    row * SQ,
                    SQ,
                    SQ,
                    squareColor
                );
            }
        }

        EndDrawing();
    }

    CloseWindow();

    return 0;
}