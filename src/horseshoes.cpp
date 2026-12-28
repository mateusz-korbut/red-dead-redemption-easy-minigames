#include "games.h"
#include "memory.h"
#include "scripthook.h"

#include <cmath>

namespace games {
namespace {

using memory::read;

constexpr const char* kScript = "$/content/mini_games/horseshoes/horseshoes";

constexpr int kPerfectChance = memory::local(28); // float percentage, used for skipped opponent throws
constexpr int kFlags = memory::local(66);
constexpr int kFlagSkipThrow = 32; // place the shoe instead of throwing it
constexpr int kState = memory::local(491);
constexpr int kStateRelease = 15;
constexpr int kStateThrown = 16;
constexpr int kStateLanded = 17;

constexpr int kTable = memory::local(99);
constexpr int kPlayerSize = 528; // the table starts with the player array
constexpr int kPlayerCount = 2;
constexpr int kShoeIndex = 160;
constexpr int kShoes = 164; // object handles
constexpr int kTurn = 1200;
constexpr int kStakes = 1268; // position of the stake at each end
constexpr int kStakeSize = 16;
constexpr int kEnd = 1308;
constexpr int kHero = 1;
constexpr int kShoesPerRound = 2;

// A ringer needs the stake between the arms of the shoe. The shoe's origin is at its closed end
// and its tips are 0.173 away, 0.093 apart (measured in the game). Turned this way it opens
// towards +x, so this offset puts the stake in the middle, with about 0.05 to spare.
constexpr scripthook::Vec3 kShoeOrientation = {0.0f, 270.0f, 0.0f};
constexpr float kShoeOffsetX = -0.08f;
constexpr float kMaxDrift = 0.03f;
constexpr float kNearStake = 0.5f;

// Centres one of the player's shoes on the stake, keeping its height.
void placeOnStake(const uint8_t* table, int shoeIndex, bool onlyIfDrifted) {
    const int end = read(table, kEnd);
    const int hero = memory::element(0, kPlayerSize, kHero);
    const int32_t shoe = read(table, memory::element(hero + kShoes, 8, shoeIndex));
    if (!shoe || end < 0 || end > 1 || read(table, kStakes) != 2) return;

    const auto stake = read<scripthook::Vec3>(table, memory::element(kStakes, kStakeSize, end));
    const scripthook::Vec3 current = scripthook::objectPosition(shoe);
    const scripthook::Vec3 target = {stake.x + kShoeOffsetX, current.y, stake.z};
    const float distance = std::hypot(current.x - target.x, current.z - target.z);
    // Written so that a bad reading (NaN) also leaves the shoe alone.
    if (!(distance < kNearStake) || (onlyIfDrifted && distance <= kMaxDrift)) return;

    scripthook::setObjectPosition(shoe, target);
    scripthook::setObjectOrientation(shoe, kShoeOrientation);
    scripthook::stopObject(shoe);
}

} // namespace

// When the player lets go of a shoe, run the game's own code for a skipped throw, which drops the
// shoe near the stake. Its spot is random and often misses, so centre the shoe right after that,
// and again if it drifted while landing. The game scores it as usual.
void horseshoes() {
    static bool active = false;
    static bool landing = false;
    static int shoe = 0;
    static float savedChance = 0.0f;
    static int32_t savedFlag = 0;

    uint8_t* statics = scripthook::staticsBase(kScript);
    if (!statics) {
        active = landing = false;
        return;
    }
    const uint8_t* table = statics + kTable;

    const int state = read(statics, kState);
    const int index = read(table, memory::element(0, kPlayerSize, kHero) + kShoeIndex);
    const bool heroThrow = read(table, 0) == kPlayerCount && read(table, kTurn) == kHero
        && index >= 0 && index < kShoesPerRound;
    const bool release = heroThrow && state == kStateRelease;

    const int32_t flags = read(statics, kFlags);
    if (release && !active) {
        savedFlag = flags & kFlagSkipThrow;
        savedChance = read<float>(statics, kPerfectChance);
        memory::write(statics, kPerfectChance, 100.0f);
        memory::write<int32_t>(statics, kFlags, flags | kFlagSkipThrow);
        active = true;
        shoe = index;
    } else if (active && !release) {
        memory::write(statics, kPerfectChance, savedChance);
        memory::write<int32_t>(statics, kFlags, (flags & ~kFlagSkipThrow) | savedFlag);
        active = false;
        landing = heroThrow && index == shoe && (state == kStateThrown || state == kStateLanded);
        if (landing) placeOnStake(table, shoe, false);
    } else if (landing && state != kStateThrown) {
        if (heroThrow && index == shoe && state == kStateLanded) placeOnStake(table, shoe, true);
        landing = false;
    }
}

} // namespace games
