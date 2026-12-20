#ifndef CHESSMASTER_GUI_THEME_H
#define CHESSMASTER_GUI_THEME_H

#include <SFML/Graphics.hpp>

#include <cmath>
#include <cstdint>

namespace gui::theme {

// Virtual design canvas (letterboxed cleanly on window resize)
inline constexpr float kWindowWidth  = 1280.f;
inline constexpr float kWindowHeight = 720.f;

// Color Palette (dark charcoal slate + warm gold + walnut/cream board)
inline const sf::Color kAppBg        (26,  29,  34);
inline const sf::Color kSidebarBg    (21,  24,  28);
inline const sf::Color kTopBarBg     (22,  25,  30);
inline const sf::Color kCardBg       (36,  40,  47);
inline const sf::Color kCardBgAlt    (31,  35,  41);
inline const sf::Color kPanelBg      (45,  50,  59);
inline const sf::Color kPanelHover   (56,  62,  73);
inline const sf::Color kDisabledBg   (38,  41,  48);
inline const sf::Color kBorder       (58,  65,  76);
inline const sf::Color kBorderLight  (78,  86,  99);

inline const sf::Color kTextPrimary  (242, 244, 247);
inline const sf::Color kTextMuted    (150, 160, 176);
inline const sf::Color kTextDim      (108, 117, 132);
inline const sf::Color kTextOnGold   (28,  23,  16);

inline const sf::Color kGold         (212, 163, 89);
inline const sf::Color kGoldBright   (230, 184, 108);
inline const sf::Color kGoldSoftBg   (212, 163, 89, 44);
inline const sf::Color kGoldHoverBg  (212, 163, 89, 68);

inline const sf::Color kLightSquare  (240, 217, 181);
inline const sf::Color kDarkSquare   (181, 136, 99);
inline const sf::Color kLastMoveTint (220, 180, 72, 108);
inline const sf::Color kSelectedTint (212, 163, 89, 118);
inline const sf::Color kLegalDot     (52,  68,  34, 130);
inline const sf::Color kCaptureRing  (52,  68,  34, 165);
inline const sf::Color kCheckRed     (224, 79,  95);
inline const sf::Color kCheckGlow    (224, 79,  95, 135);
inline const sf::Color kDangerBg     (224, 79,  95, 42);
inline const sf::Color kSuccessGreen (96,  186, 125);

inline const sf::Color kWhitePieceFill    (248, 244, 234);
inline const sf::Color kWhitePieceShade   (216, 208, 192);
inline const sf::Color kWhitePieceOutline (52,  48,  44);

inline const sf::Color kBlackPieceFill    (42,  45,  52);
inline const sf::Color kBlackPieceShade   (28,  30,  36);
inline const sf::Color kBlackPieceOutline (212, 206, 194);

// Gameplay screen board geometry
inline constexpr float kTopBarHeight = 58.f;
inline constexpr float kBoardSize    = 536.f;
inline constexpr float kSquareSize   = kBoardSize / 8.f;
inline constexpr float kBoardX       = 212.f;
inline constexpr float kBoardY       = 128.f;

inline sf::FloatRect makeRect(float x, float y, float w, float h) {
    return sf::FloatRect({x, y}, {w, h});
}

inline bool contains(const sf::FloatRect& r, sf::Vector2f p) {
    return p.x >= r.position.x && p.x <= r.position.x + r.size.x &&
           p.y >= r.position.y && p.y <= r.position.y + r.size.y;
}

inline void drawRoundedRect(sf::RenderWindow& window, const sf::FloatRect& rect,
                            float radius, sf::Color fill,
                            sf::Color outline = sf::Color::Transparent,
                            float outlineThickness = 0.f) {
    const float w = rect.size.x;
    const float h = rect.size.y;
    if (w <= 0.f || h <= 0.f) return;

    float r = radius;
    if (r > w * 0.5f) r = w * 0.5f;
    if (r > h * 0.5f) r = h * 0.5f;

    sf::ConvexShape shape;
    if (r < 0.5f) {
        shape.setPointCount(4);
        shape.setPoint(0, {rect.position.x, rect.position.y});
        shape.setPoint(1, {rect.position.x + w, rect.position.y});
        shape.setPoint(2, {rect.position.x + w, rect.position.y + h});
        shape.setPoint(3, {rect.position.x, rect.position.y + h});
    } else {
        constexpr int kSeg = 6;
        shape.setPointCount(kSeg * 4);
        constexpr float kPi = 3.14159265359f;
        const sf::Vector2f centers[4] = {
            {rect.position.x + w - r, rect.position.y + r},
            {rect.position.x + w - r, rect.position.y + h - r},
            {rect.position.x + r,     rect.position.y + h - r},
            {rect.position.x + r,     rect.position.y + r}
        };
        const float startAngles[4] = {-kPi * 0.5f, 0.f, kPi * 0.5f, kPi};
        std::size_t idx = 0;
        for (int c = 0; c < 4; ++c) {
            for (int i = 0; i < kSeg; ++i) {
                const float a = startAngles[c] + (kPi * 0.5f) * (static_cast<float>(i) / static_cast<float>(kSeg - 1));
                shape.setPoint(idx++, {centers[c].x + std::cos(a) * r,
                                       centers[c].y + std::sin(a) * r});
            }
        }
    }
    shape.setFillColor(fill);
    if (outlineThickness > 0.f) {
        shape.setOutlineColor(outline);
        shape.setOutlineThickness(outlineThickness);
    }
    window.draw(shape);
}

} // namespace gui::theme

#endif // CHESSMASTER_GUI_THEME_H
