#include "Types.h"

#include <algorithm>
#include <cctype>

namespace core {

const char *toString(Color c) noexcept {
    switch (c) {
    case Color::Red:    return "red";
    case Color::Blue:   return "blue";
    case Color::Green:  return "green";
    case Color::Yellow: return "yellow";
    case Color::Purple: return "purple";
    case Color::Orange: return "orange";
    case Color::Cyan:   return "cyan";
    case Color::Pink:   return "pink";
    case Color::None:   return "none";
    }
    return "none";
}

const char *toString(Direction d) noexcept {
    switch (d) {
    case Direction::Up:    return "up";
    case Direction::Down:  return "down";
    case Direction::Left:  return "left";
    case Direction::Right: return "right";
    }
    return "right";
}

namespace {
std::string lower(const std::string &s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return out;
}
} // namespace

Color colorFromString(const std::string &s) noexcept {
    const std::string v = lower(s);
    if (v == "red")    return Color::Red;
    if (v == "blue")   return Color::Blue;
    if (v == "green")  return Color::Green;
    if (v == "yellow") return Color::Yellow;
    if (v == "purple") return Color::Purple;
    if (v == "orange") return Color::Orange;
    if (v == "cyan")   return Color::Cyan;
    if (v == "pink")   return Color::Pink;
    return Color::None;
}

Direction directionFromString(const std::string &s) noexcept {
    const std::string v = lower(s);
    if (v == "up")    return Direction::Up;
    if (v == "down")  return Direction::Down;
    if (v == "left")  return Direction::Left;
    if (v == "right") return Direction::Right;
    return Direction::Right;
}

} // namespace core
