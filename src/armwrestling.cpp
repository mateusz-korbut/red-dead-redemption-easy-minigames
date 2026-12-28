#include "games.h"
#include "memory.h"
#include "scripthook.h"

namespace games {
namespace {

using memory::read;

constexpr const char* kScript = "$/content/mini_games/armwrestling/armwrestling";

constexpr int kState = memory::local(1);
constexpr int kStateWrestling = 6;
constexpr int kOpponentAction = memory::local(52);
constexpr int32_t kActionNothing = -1;

constexpr int kTable = memory::local(95);
constexpr int kTableHeader = 3;
constexpr int kWrestlerSize = 216; // the table starts with the wrestler array
constexpr int kStrength = 140;
constexpr int kArmPosition = 704; // 0 = lost, 0.5 = start, 1 = won
constexpr int kOpponent = 0;
constexpr int kHero = 1;

constexpr float kFullStrength = 1.0f; // slamming needs exactly this
constexpr float kMinOpponentStrength = 0.2f;
constexpr float kStartPosition = 0.5f;

} // namespace

// Keeps the player strong and the opponent tired. The player still has to push.
void armWrestling() {
    uint8_t* statics = scripthook::staticsBase(kScript);
    if (!statics || read(statics, kState) != kStateWrestling) return;
    uint8_t* table = statics + kTable;
    if (read(table, 0) != kTableHeader) return;

    memory::write(table, memory::element(0, kWrestlerSize, kHero) + kStrength, kFullStrength);
    memory::write(table, memory::element(0, kWrestlerSize, kOpponent) + kStrength, kMinOpponentStrength);
    // The opponent may resist while losing, but never pushes the arm past the start.
    if (read<float>(table, kArmPosition) <= kStartPosition) memory::write(statics, kOpponentAction, kActionNothing);
}

} // namespace games
