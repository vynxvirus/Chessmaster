#include "PieceRenderer.h"
#include "Theme.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <vector>

namespace gui {
namespace {

sf::Color withAlpha(sf::Color c, float scale) {
    int a = static_cast<int>(c.a * scale);
    if (a < 0) a = 0;
    if (a > 255) a = 255;
    return sf::Color(c.r, c.g, c.b, static_cast<std::uint8_t>(a));
}

// Helper to draw a normalized polygon where coordinates are in [-1, 1] x [-1, 1]
void drawPoly(sf::RenderWindow& window, sf::Vector2f center, float half,
              const std::vector<sf::Vector2f>& pts,
              sf::Color fill, sf::Color outline, float outlineThick) {
    sf::ConvexShape shape(pts.size());
    for (std::size_t i = 0; i < pts.size(); ++i) {
        shape.setPoint(i, {center.x + pts[i].x * half,
                           center.y + pts[i].y * half});
    }
    shape.setFillColor(fill);
    if (outlineThick > 0.f) {
        shape.setOutlineColor(outline);
        shape.setOutlineThickness(outlineThick);
    }
    window.draw(shape);
}

void drawDisc(sf::RenderWindow& window, sf::Vector2f center, float half,
              sf::Vector2f offset, float radiusNorm,
              sf::Color fill, sf::Color outline, float outlineThick) {
    const float r = radiusNorm * half;
    sf::CircleShape c(r, 20);
    c.setOrigin({r, r});
    c.setPosition({center.x + offset.x * half, center.y + offset.y * half});
    c.setFillColor(fill);
    if (outlineThick > 0.f) {
        c.setOutlineColor(outline);
        c.setOutlineThickness(outlineThick);
    }
    window.draw(c);
}

void drawLine(sf::RenderWindow& window, sf::Vector2f a, sf::Vector2f b,
              float thickness, sf::Color color) {
    const sf::Vector2f d = b - a;
    const float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 0.001f) return;
    sf::RectangleShape rect({len, thickness});
    rect.setOrigin({0.f, thickness * 0.5f});
    rect.setPosition(a);
    rect.setRotation(sf::radians(std::atan2(d.y, d.x)));
    rect.setFillColor(color);
    window.draw(rect);
}

void drawBase(sf::RenderWindow& window, sf::Vector2f center, float half,
              float widthNorm, sf::Color fill, sf::Color outline, float outlineThick) {
    // Classic stepped Staunton pedestal
    const float w1 = widthNorm;
    const float w2 = widthNorm * 0.84f;
    drawPoly(window, center, half, {
        {-w1, 0.80f}, {w1, 0.80f},
        {w1 * 0.96f, 0.64f}, {w2, 0.56f},
        {-w2, 0.56f}, {-w1 * 0.96f, 0.64f}
    }, fill, outline, outlineThick);
}

void drawAccentLine(sf::RenderWindow& window, sf::Vector2f center, float half,
                    float x1, float y1, float x2, float y2, float thick, sf::Color color) {
    drawLine(window,
             {center.x + x1 * half, center.y + y1 * half},
             {center.x + x2 * half, center.y + y2 * half},
             thick, color);
}

} // namespace

void PieceRenderer::drawPiece(sf::RenderWindow& window, char pieceChar,
                              sf::Vector2f center, float size,
                              bool withShadow, float alphaScale) {
    if (pieceChar == '.' || pieceChar == '\0') return;
    const bool isWhite = (pieceChar >= 'A' && pieceChar <= 'Z');
    const char kind = static_cast<char>(std::toupper(static_cast<unsigned char>(pieceChar)));
    const float half = size * 0.48f;
    const float stroke = std::max(1.1f, size * 0.032f);
    const float detail = std::max(0.9f, size * 0.025f);

    const sf::Color fill    = withAlpha(isWhite ? theme::kWhitePieceFill    : theme::kBlackPieceFill, alphaScale);
    const sf::Color outline = withAlpha(isWhite ? theme::kWhitePieceOutline : theme::kBlackPieceOutline, alphaScale);
    const sf::Color accent  = withAlpha(isWhite ? sf::Color(86, 80, 72)     : sf::Color(196, 190, 178), alphaScale);

    // Subtle ground contact shadow
    if (withShadow) {
        sf::CircleShape shadow(half * 0.66f, 20);
        shadow.setOrigin({half * 0.66f, half * 0.66f});
        shadow.setScale({1.f, 0.24f});
        shadow.setPosition({center.x, center.y + half * 0.78f});
        shadow.setFillColor(withAlpha(sf::Color(0, 0, 0, 78), alphaScale));
        window.draw(shadow);
    }

    switch (kind) {
        case 'P': { // Pawn
            drawPoly(window, center, half, {
                {-0.46f, 0.60f}, {0.46f, 0.60f},
                {0.26f, 0.14f}, {0.17f, -0.10f},
                {-0.17f, -0.10f}, {-0.26f, 0.14f}
            }, fill, outline, stroke);
            drawBase(window, center, half, 0.56f, fill, outline, stroke);
            // Collar
            drawPoly(window, center, half, {
                {-0.30f, -0.04f}, {0.30f, -0.04f},
                {0.24f, -0.16f}, {-0.24f, -0.16f}
            }, fill, outline, stroke);
            // Head
            drawDisc(window, center, half, {0.f, -0.36f}, 0.25f, fill, outline, stroke);
            break;
        }
        case 'R': { // Rook
            // Tower body
            drawPoly(window, center, half, {
                {-0.42f, 0.58f}, {0.42f, 0.58f},
                {0.32f, -0.22f}, {-0.32f, -0.22f}
            }, fill, outline, stroke);
            drawBase(window, center, half, 0.62f, fill, outline, stroke);
            // Battlement top with crenellations
            drawPoly(window, center, half, {
                {-0.46f, -0.20f}, {0.46f, -0.20f},
                {0.50f, -0.38f}, {0.50f, -0.66f},
                {0.28f, -0.66f}, {0.28f, -0.46f},
                {0.11f, -0.46f}, {0.11f, -0.66f},
                {-0.11f, -0.66f}, {-0.11f, -0.46f},
                {-0.28f, -0.46f}, {-0.28f, -0.66f},
                {-0.50f, -0.66f}, {-0.50f, -0.38f}
            }, fill, outline, stroke);
            if (size >= 34.f) {
                drawAccentLine(window, center, half, -0.34f, -0.22f, 0.34f, -0.22f, detail, accent);
                drawAccentLine(window, center, half, -0.36f, 0.44f, 0.36f, 0.44f, detail, accent);
            }
            break;
        }
        case 'N': { // Knight
            // Classic silhouette facing left
            drawPoly(window, center, half, {
                {-0.48f, 0.58f}, {0.50f, 0.58f},
                {0.48f, 0.24f}, {0.42f, -0.10f},
                {0.26f, -0.44f}, {0.02f, -0.68f},
                {-0.12f, -0.58f}, {-0.16f, -0.74f},
                {-0.26f, -0.54f}, {-0.46f, -0.36f},
                {-0.60f, -0.12f}, {-0.54f, 0.06f},
                {-0.36f, 0.08f}, {-0.18f, -0.02f},
                {-0.10f, 0.14f}, {-0.34f, 0.34f}
            }, fill, outline, stroke);
            drawBase(window, center, half, 0.62f, fill, outline, stroke);
            if (size >= 30.f) {
                // Eye & nostril
                drawDisc(window, center, half, {-0.22f, -0.34f}, 0.055f, accent, outline, 0.f);
                drawDisc(window, center, half, {-0.48f, -0.10f}, 0.036f, accent, outline, 0.f);
                // Mane curve accent
                drawAccentLine(window, center, half, 0.16f, -0.42f, 0.32f, 0.12f, detail, accent);
                drawAccentLine(window, center, half, 0.06f, -0.52f, 0.20f, 0.08f, detail * 0.8f, accent);
            }
            break;
        }
        case 'B': { // Bishop
            drawPoly(window, center, half, {
                {-0.46f, 0.58f}, {0.46f, 0.58f},
                {0.26f, 0.18f}, {0.20f, 0.04f},
                {-0.20f, 0.04f}, {-0.26f, 0.18f}
            }, fill, outline, stroke);
            drawBase(window, center, half, 0.60f, fill, outline, stroke);
            // Collar
            drawPoly(window, center, half, {
                {-0.32f, 0.06f}, {0.32f, 0.06f},
                {0.26f, -0.06f}, {-0.26f, -0.06f}
            }, fill, outline, stroke);
            // Mitre head
            drawPoly(window, center, half, {
                {-0.24f, -0.04f}, {0.24f, -0.04f},
                {0.34f, -0.26f}, {0.24f, -0.50f},
                {0.0f, -0.68f},
                {-0.24f, -0.50f}, {-0.34f, -0.26f}
            }, fill, outline, stroke);
            // Top finial
            drawDisc(window, center, half, {0.f, -0.74f}, 0.09f, fill, outline, stroke);
            // Diagonal mitre cut
            if (size >= 28.f) {
                drawAccentLine(window, center, half, -0.06f, -0.34f, 0.22f, -0.50f, detail * 1.15f, outline);
                drawAccentLine(window, center, half, -0.10f, -0.22f, 0.10f, -0.22f, detail, accent);
                drawAccentLine(window, center, half, 0.f, -0.32f, 0.f, -0.12f, detail, accent);
            }
            break;
        }
        case 'Q': { // Queen
            // Body & crown spikes
            drawPoly(window, center, half, {
                {-0.48f, 0.58f}, {0.48f, 0.58f},
                {0.44f, 0.24f}, {0.70f, -0.36f},
                {0.32f, -0.06f}, {0.36f, -0.56f},
                {0.10f, -0.12f}, {0.0f, -0.64f},
                {-0.10f, -0.12f}, {-0.36f, -0.56f},
                {-0.32f, -0.06f}, {-0.70f, -0.36f},
                {-0.44f, 0.24f}
            }, fill, outline, stroke);
            drawBase(window, center, half, 0.64f, fill, outline, stroke);
            // Crown pearls
            const float pr = 0.085f;
            drawDisc(window, center, half, {-0.70f, -0.40f}, pr, fill, outline, stroke);
            drawDisc(window, center, half, {-0.36f, -0.60f}, pr, fill, outline, stroke);
            drawDisc(window, center, half, { 0.00f, -0.69f}, pr * 1.1f, fill, outline, stroke);
            drawDisc(window, center, half, { 0.36f, -0.60f}, pr, fill, outline, stroke);
            drawDisc(window, center, half, { 0.70f, -0.40f}, pr, fill, outline, stroke);
            if (size >= 30.f) {
                drawAccentLine(window, center, half, -0.40f, 0.34f, 0.40f, 0.34f, detail, accent);
                drawAccentLine(window, center, half, -0.44f, 0.46f, 0.44f, 0.46f, detail, accent);
            }
            break;
        }
        case 'K': { // King
            // Cross at top
            drawAccentLine(window, center, half, 0.f, -0.84f, 0.f, -0.44f, std::max(2.f, size * 0.075f), outline);
            drawAccentLine(window, center, half, -0.18f, -0.70f, 0.18f, -0.70f, std::max(2.f, size * 0.075f), outline);
            drawAccentLine(window, center, half, 0.f, -0.81f, 0.f, -0.48f, std::max(1.2f, size * 0.036f), fill);
            drawAccentLine(window, center, half, -0.15f, -0.70f, 0.15f, -0.70f, std::max(1.2f, size * 0.036f), fill);
            // Crown lobes
            drawPoly(window, center, half, {
                {-0.46f, 0.58f}, {0.46f, 0.58f},
                {0.44f, 0.28f}, {0.66f, -0.06f},
                {0.58f, -0.34f}, {0.30f, -0.44f},
                {0.08f, -0.26f}, {0.0f, -0.46f},
                {-0.08f, -0.26f}, {-0.30f, -0.44f},
                {-0.58f, -0.34f}, {-0.66f, -0.06f},
                {-0.44f, 0.28f}
            }, fill, outline, stroke);
            drawBase(window, center, half, 0.64f, fill, outline, stroke);
            if (size >= 30.f) {
                drawAccentLine(window, center, half, 0.f, -0.28f, 0.f, 0.34f, detail, accent);
                drawAccentLine(window, center, half, -0.40f, 0.34f, 0.40f, 0.34f, detail, accent);
                drawAccentLine(window, center, half, -0.44f, 0.46f, 0.44f, 0.46f, detail, accent);
            }
            break;
        }
        default: break;
    }
}

void PieceRenderer::drawCrownIcon(sf::RenderWindow& window, sf::Vector2f center,
                                  float size, sf::Color color) {
    const float h = size * 0.5f;
    drawPoly(window, center, h, {
        {-0.76f, 0.58f}, {0.76f, 0.58f},
        {0.88f, -0.28f}, {0.34f, 0.14f},
        {0.0f, -0.56f}, {-0.34f, 0.14f},
        {-0.88f, -0.28f}
    }, color, sf::Color::Transparent, 0.f);
    sf::RectangleShape bar({size * 0.78f, size * 0.13f});
    bar.setOrigin({bar.getSize().x * 0.5f, bar.getSize().y * 0.5f});
    bar.setPosition({center.x, center.y + h * 0.80f});
    bar.setFillColor(color);
    window.draw(bar);
    drawDisc(window, center, h, {-0.88f, -0.34f}, 0.11f, color, sf::Color::Transparent, 0.f);
    drawDisc(window, center, h, { 0.00f, -0.64f}, 0.12f, color, sf::Color::Transparent, 0.f);
    drawDisc(window, center, h, { 0.88f, -0.34f}, 0.11f, color, sf::Color::Transparent, 0.f);
}

void PieceRenderer::drawClockIcon(sf::RenderWindow& window, sf::Vector2f center,
                                  float radius, sf::Color color) {
    sf::CircleShape ring(radius, 20);
    ring.setOrigin({radius, radius});
    ring.setPosition(center);
    ring.setFillColor(sf::Color::Transparent);
    ring.setOutlineColor(color);
    ring.setOutlineThickness(1.8f);
    window.draw(ring);
    drawLine(window, center, {center.x, center.y - radius * 0.58f}, 1.8f, color);
    drawLine(window, center, {center.x + radius * 0.42f, center.y + radius * 0.2f}, 1.8f, color);
}

void PieceRenderer::drawHandshakeIcon(sf::RenderWindow& window, sf::Vector2f center,
                                      float size, sf::Color color) {
    const float h = size * 0.5f;
    // Minimalist symmetric balance / draw bars icon
    sf::RectangleShape topBar({h * 1.4f, h * 0.28f});
    topBar.setOrigin({topBar.getSize().x * 0.5f, topBar.getSize().y * 0.5f});
    topBar.setPosition({center.x, center.y - h * 0.28f});
    topBar.setFillColor(color);
    window.draw(topBar);
    sf::RectangleShape botBar({h * 1.4f, h * 0.28f});
    botBar.setOrigin({botBar.getSize().x * 0.5f, botBar.getSize().y * 0.5f});
    botBar.setPosition({center.x, center.y + h * 0.28f});
    botBar.setFillColor(color);
    window.draw(botBar);
}

void PieceRenderer::drawCheckBadge(sf::RenderWindow& window, const sf::Font& font,
                                   sf::Vector2f center) {
    sf::FloatRect badge = theme::makeRect(center.x - 26.f, center.y - 9.f, 52.f, 18.f);
    theme::drawRoundedRect(window, badge, 6.f, theme::kCheckRed);
    sf::Text text(font);
    text.setString("CHECK");
    text.setCharacterSize(10);
    text.setStyle(sf::Text::Bold);
    text.setFillColor(sf::Color::White);
    sf::FloatRect b = text.getLocalBounds();
    text.setOrigin({b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f});
    text.setPosition(center);
    window.draw(text);
}

} // namespace gui
