#include "games.h"
#include "memory.h"
#include "overlay.h"
#include "scripthook.h"

#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace games {
namespace {

using memory::read;

constexpr const char* kScript = "$/content/mini_games/liarsdice/liarsdice";

constexpr int kState = memory::local(127);
constexpr int kStateRolled = 5; // dice are rolled in state 4 and their models built in state 7
constexpr int kStateShaking = 6;

constexpr int kTable = memory::local(131);
constexpr int kPlayerSize = 360; // the table starts with the player array
constexpr int kPlayerDiceSlot = 124;
constexpr int kSeats = 2168; // per seat: occupied flag, player index
constexpr int kSeatSize = 16;
constexpr int kMaxSeats = 6;
constexpr int kHeroSeat = 2280;
constexpr int kBidAmount = 2288;
constexpr int kBidFace = 2292;

constexpr int kDiceSlots = memory::local(753);
constexpr int kDiceSlotSize = 72;
constexpr int kDiceSlotCount = 16;
constexpr int kDiceLeft = 48;
constexpr int kMaxDice = 5;
constexpr int kFaces = 6;

struct Player {
    int dice; // offset of this player's dice array
    int diceLeft;
    bool hero;
};

using FaceCounts = std::array<int, kFaces + 1>; // indexed by face, 1-6

std::vector<Player> readPlayers(const uint8_t* statics) {
    const uint8_t* table = statics + kTable;
    std::vector<Player> players;
    if (read(table, 0) != kMaxSeats || read(statics, kDiceSlots) != kDiceSlotCount) return players;
    for (int seat = 0; seat < kMaxSeats; ++seat) {
        const int offset = memory::element(kSeats, kSeatSize, seat);
        const int index = read(table, offset + 4);
        if (!read(table, offset) || index < 0 || index >= kMaxSeats) continue;
        const int slot = read(table, memory::element(0, kPlayerSize, index) + kPlayerDiceSlot);
        if (slot < 0 || slot >= kDiceSlotCount) continue;
        const int dice = memory::element(kDiceSlots, kDiceSlotSize, slot);
        const int left = std::clamp(read(statics, dice + kDiceLeft), 0, kMaxDice);
        if (left > 0) players.push_back({dice, left, seat == read(table, kHeroSeat)});
    }
    return players;
}

int dieOffset(const Player& p, int die) { return memory::element(p.dice, 8, die); }

FaceCounts countFaces(const uint8_t* statics, const std::vector<Player>& players) {
    FaceCounts counts{};
    for (const Player& p : players)
        for (int i = 0; i < p.diceLeft; ++i) {
            const int face = read(statics, dieOffset(p, i));
            if (face >= 1 && face <= kFaces) ++counts[face];
        }
    return counts;
}

std::string bidText(int amount, int face) { return std::to_string(amount) + " x " + std::to_string(face); }

// The move that cannot cost the player a die.
std::string advise(const FaceCounts& counts, int amount, int face) {
    if (amount > 0 && face >= 1 && face <= kFaces) {
        if (counts[face] < amount) return "Call bluff";
        if (counts[face] == amount) return "Spot on";
    } else {
        amount = face = 0;
    }
    // Raise to a true bid. Stay below the real total if possible, because an exact bid
    // loses to "spot on". The amount can stay the same only when moving to a higher face.
    for (int margin = 1; margin >= 0; --margin)
        for (int raise = std::max(amount, 1); raise <= amount + 1; ++raise)
            for (int f = kFaces; f >= 1; --f)
                if ((raise > amount || f > face) && counts[f] >= raise + margin) return "Bid " + bidText(raise, f);
    return "-";
}

} // namespace

void liarsDice() {
    uint8_t* statics = scripthook::staticsBase(kScript);
    if (!statics) return;

    const std::vector<Player> players = readPlayers(statics);
    const bool playing = players.size() >= 2
        && std::any_of(players.begin(), players.end(), [](const Player& p) { return p.hero; });
    if (!playing) return;

    // Everyone rolls sixes. Opponents judge a bid only from their own dice, so they call
    // bluff long before a bid on sixes reaches the real total.
    const int state = read(statics, kState);
    if (state == kStateRolled || state == kStateShaking)
        for (const Player& p : players)
            for (int i = 0; i < p.diceLeft; ++i) memory::write<int32_t>(statics, dieOffset(p, i), kFaces);

    const uint8_t* table = statics + kTable;
    const FaceCounts counts = countFaces(statics, players);
    const int amount = read(table, kBidAmount), face = read(table, kBidFace);

    std::vector<overlay::Line> lines;
    if (amount > 0 && face >= 1 && face <= kFaces)
        lines.push_back({"Bid  " + bidText(amount, face) + "  (real: " + std::to_string(counts[face]) + ")"});
    lines.push_back({"Best move  " + advise(counts, amount, face)});
    for (const Player& p : players) {
        std::string text = p.hero ? "You " : "Opponent ";
        for (int i = 0; i < p.diceLeft; ++i) text += " " + std::to_string(read(statics, dieOffset(p, i)));
        lines.push_back({text, p.hero ? overlay::Style::You : overlay::Style::Opponent});
    }
    overlay::draw(lines);
}

} // namespace games
