#ifndef CHESSMASTER_GUI_PIECE_RENDERER_H
#define CHESSMASTER_GUI_PIECE_RENDERER_H

#include <SFML/Graphics.hpp>

namespace gui {

// Draws crisp procedural 2D Staunton-style chess pieces and small UI icons.
// Requires zero external PNG/SVG image assets.
class PieceRenderer {
public:
    // pieceChar: 'P','R','N','B','Q','K' (White) or 'p','r','n','b','q','k' (Black)
    static void drawPiece(sf::RenderWindow& window, char pieceChar,
                          sf::Vector2f center, float size,
                          bool withShadow = true, float alphaScale = 1.f);

    static void drawCrownIcon(sf::RenderWindow& window, sf::Vector2f center,
                              float size, sf::Color color);

    static void drawClockIcon(sf::RenderWindow& window, sf::Vector2f center,
                              float radius, sf::Color color);

    static void drawHandshakeIcon(sf::RenderWindow& window, sf::Vector2f center,
                                  float size, sf::Color color);

    static void drawCheckBadge(sf::RenderWindow& window, const sf::Font& font,
                               sf::Vector2f center);
};

} // namespace gui

#endif // CHESSMASTER_GUI_PIECE_RENDERER_H
