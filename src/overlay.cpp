#include "overlay.h"

#include "scripthook.h"

namespace overlay {

void draw(const std::vector<Line>& lines) {
    constexpr float x = 0.012f, top = 0.10f, width = 0.20f, height = 0.026f, size = 0.022f;
    scripthook::drawPanel(x - 0.006f, top - 0.006f, width, height * lines.size() + 0.012f);

    float y = top;
    for (const Line& line : lines) {
        const COLORREF color = line.style == Style::You ? RGB(140, 255, 160)
                             : line.style == Style::Opponent ? RGB(255, 210, 140)
                                                             : RGB(255, 255, 255);
        scripthook::drawText(x, y, line.text.c_str(), color, size);
        y += height;
    }
}

} // namespace overlay
