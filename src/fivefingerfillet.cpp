#include "games.h"
#include "memory.h"
#include "scripthook.h"

namespace games {
namespace {

using memory::read;

constexpr const char* kScript = "$/content/mini_games/fivefingerfillet/fivefingerfillet";

constexpr int kAutoPress = memory::local(34); // the script accepts this as the correct button
constexpr int kInputState = memory::local(82);
constexpr int kPromptShown = 6;
constexpr int kPromptLate = 7;

constexpr int kTable = memory::local(148);
constexpr int kPlayerCount = 2;

} // namespace

// Presses the right button as soon as the prompt appears. The player still starts each round.
void fiveFingerFillet() {
    uint8_t* statics = scripthook::staticsBase(kScript);
    if (!statics || read(statics, kTable) != kPlayerCount) return;

    // Must be off in every other state: before the prompt it counts as pressing too early.
    const int input = read(statics, kInputState);
    const int32_t press = input == kPromptShown || input == kPromptLate;
    if (read(statics, kAutoPress) != press) memory::write(statics, kAutoPress, press);
}

} // namespace games
