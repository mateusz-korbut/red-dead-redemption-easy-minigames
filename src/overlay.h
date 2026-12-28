#pragma once

#include <string>
#include <vector>

namespace overlay {

enum class Style { Normal, You, Opponent };

struct Line {
    std::string text;
    Style style = Style::Normal;
};

// Draws a small panel at the top left. Call every frame.
void draw(const std::vector<Line>& lines);

} // namespace overlay
