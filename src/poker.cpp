#include "cards.h"
#include "games.h"
#include "memory.h"
#include "overlay.h"
#include "scripthook.h"

#include <algorithm>
#include <iterator>
#include <string>
#include <vector>

namespace games {
namespace {

using cards::Card;
using memory::read;

// Every poker table in the game runs this one script.
constexpr const char* kScript = "$/content/mini_games/poker01/poker01";

// Byte offsets, confirmed in the live game.
constexpr int kTable = memory::local(381);

constexpr int kSeatBlocks = 12; // player data, stored in join order (not by seat)
constexpr int kSeatBlockSize = 328;
constexpr int kBlockCards = 80;
constexpr int kBlockCardCount = 184;
constexpr int kBlockStack = 200;

constexpr int kSeats = 1988; // per physical seat: occupied flag, block index
constexpr int kSeatSize = 16;
constexpr int kHeroSeat = 2120;
constexpr int kDealerSeat = 2124;

constexpr int kDeckCards = 2140;
constexpr int kDeckDrawIndex = 2556;
constexpr int kDeckCount = 2560;

constexpr int kBoardCards = 2572;
constexpr int kBoardCount = 2676;

constexpr int kMaxSeats = 6;
constexpr int kBoardSize = 5;

struct Player {
    int seat;
    int block;
    int stack;
    int cardCount;
    bool hero;
};

// Board As Ks Qs Qh 2d. The hero has a royal flush on the flop.
constexpr Card kBoard[kBoardSize] = {{12, 3}, {11, 3}, {10, 3}, {10, 2}, {0, 1}};
constexpr int kRoyalBoardCards = 3;
constexpr Card kHeroHand[2] = {{8, 3}, {9, 3}}; // Ts Js

// Strong losing hands, so opponents bet. The biggest stack gets the first one.
constexpr Card kOpponentHands[kMaxSeats - 1][2] = {
    {{10, 0}, {10, 1}}, // Qc Qd: quads on the turn
    {{12, 0}, {12, 1}}, // Ac Ad: full house on the turn
    {{11, 0}, {11, 1}}, // Kc Kd: full house on the turn
    {{9, 0}, {8, 0}},   // Jc Tc: straight
    {{12, 2}, {11, 2}}, // Ah Kh: two pair
};

int blockOffset(int block) { return memory::element(kSeatBlocks, kSeatBlockSize, block); }

// Players in seat order. Empty if this does not look like an active table.
std::vector<Player> readPlayers(const uint8_t* table) {
    std::vector<Player> players;
    if (read(table, kSeats) != kMaxSeats) return players;
    const int heroSeat = read(table, kHeroSeat);
    for (int seat = 0; seat < kMaxSeats; ++seat) {
        const int offset = memory::element(kSeats, kSeatSize, seat);
        const int block = read(table, offset + 4);
        if (!read(table, offset) || block < 0 || block >= kMaxSeats) continue;
        const int data = blockOffset(block);
        players.push_back({seat, block, read(table, data + kBlockStack),
                           read(table, data + kBlockCardCount), seat == heroSeat});
    }
    return players;
}

bool beforeDeal(const uint8_t* table, const std::vector<Player>& players) {
    return read(table, kDeckDrawIndex) == 0 && read(table, kBoardCount) == 0
        && std::all_of(players.begin(), players.end(), [](const Player& p) { return p.cardCount == 0; });
}

// The cards wanted on top of the deck, in deal order.
std::vector<cards::Wanted> planDeal(const uint8_t* table, const std::vector<Player>& players) {
    const int dealer = read(table, kDealerSeat);
    const auto heroes = std::count_if(players.begin(), players.end(), [](const Player& p) { return p.hero; });
    if (heroes != 1 || dealer < 0 || dealer >= kMaxSeats) return {};

    std::vector<Player> opponents;
    std::copy_if(players.begin(), players.end(), std::back_inserter(opponents),
                 [](const Player& p) { return !p.hero; });
    std::stable_sort(opponents.begin(), opponents.end(),
                     [](const Player& a, const Player& b) { return a.stack > b.stack; });

    const Card* handBySeat[kMaxSeats] = {};
    for (const Player& p : players)
        if (p.hero) handBySeat[p.seat] = kHeroHand;
    for (size_t i = 0; i < opponents.size(); ++i) handBySeat[opponents[i].seat] = kOpponentHands[i];

    // One card each starting left of the dealer, twice, then the board. No burn cards.
    // The royal flush cards are required: without them the hero could lose. A card can be
    // missing because the game leaves out one hidden with the cheating device, and always
    // leaves out 2c on the first hand at a new table.
    std::vector<cards::Wanted> deal;
    for (int round = 0; round < 2; ++round)
        for (int k = 1; k <= kMaxSeats; ++k)
            if (const Card* hand = handBySeat[(dealer + k) % kMaxSeats])
                deal.push_back({hand[round], hand == kHeroHand});
    for (int i = 0; i < kBoardSize; ++i) deal.push_back({kBoard[i], i < kRoyalBoardCards});
    return deal;
}

} // namespace

void poker() {
    uint8_t* statics = scripthook::staticsBase(kScript);
    if (!statics) return;
    uint8_t* table = statics + kTable;

    const std::vector<Player> players = readPlayers(table);
    if (players.size() < 2) return;

    // Runs every frame until the first card: the dealer, stacks and deck can still change.
    if (beforeDeal(table, players))
        cards::stackDeck(table + kDeckCards, read(table, kDeckCount), planDeal(table, players));

    const int boardCount = std::clamp(read(table, kBoardCount), 0, kBoardSize);
    std::vector<overlay::Line> lines = {{"Board  " + cards::text(table + kBoardCards, boardCount)}};
    for (const Player& p : players) {
        const std::string hand = cards::text(table + blockOffset(p.block) + kBlockCards, std::clamp(p.cardCount, 0, 2));
        lines.push_back({(p.hero ? "You  " : "Opponent  ") + hand + "  $" + std::to_string(p.stack),
                         p.hero ? overlay::Style::You : overlay::Style::Opponent});
    }
    overlay::draw(lines);
}

} // namespace games
