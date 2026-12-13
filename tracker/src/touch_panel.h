#pragma once
#include <algorithm>

namespace touch {
constexpr int rows = 7;
constexpr int columns(int row) { return row == 0 ? 5 : 4; }
struct Layout {
  int width, height;
  int top() const { return std::min(width * 3 / 4, height * 45 / 100); }
  int bottom() const { return height - height / 40; }
  int y(int row) const { return top() + (bottom() - top()) * row / rows; }
  int x(int row, int column) const { return width * column / columns(row); }
  int hit(int px, int py) const {
    if (px < 0 || px >= width || py < top() || py >= bottom()) return -1;
    int r = 0, c = 0;
    while (r + 1 < rows && py >= y(r + 1)) ++r;
    while (c + 1 < columns(r) && px >= x(r, c + 1)) ++c;
    return r * 5 + c;
  }
};
constexpr int panel = 0x30251a;
constexpr int amber = 0xffb54d;
constexpr int bright = 0xffd28b;
constexpr int background = 0x15110b;
constexpr int line = 0x91632d;
const char* label(int id);
bool selected(int id);
void press(int id);
}
