#include "cards.h"
#include "games.h"
#include "memory.h"
#include "overlay.h"
#include "scripthook.h"

#include <algorithm>
#include <string>
#include <vector>

namespace games {
namespace {

using cards::Card;
using memory::read;

constexpr const char* kScript = "$/content/mini_games/blackjack01/blackjack01";

constexpr int kTable = memory::local(110);

constexpr int kDealerHands = 136;
constexpr int kPlayers = 736; // in join order (not by seat)
constexpr int kPlayerSize = 696;
constexpr int kPlayerHands = 136;
constexpr int kHandCards = 8;
constexpr int kHandCardCount = 176;
constexpr int kMaxHandCards = 10;

constexpr int kSeats = 2832; // per seat: occupied flag, player index
constexpr int kSeatSize = 40;
constexpr int kHeroSeat = 2968;
constexpr int kMaxSeats = 3;

constexpr int kDeck = 2976; // the array header holds the deck size
constexpr int kDeckCards = 2984;
constexpr int kDeckDrawIndex = 3400;
constexpr int kDeckSize = 52;

constexpr Card kHeroHand[2] = {{12, 3}, {11, 3}};  // As Ks: 21
constexpr Card kDealerHand[2] = {{8, 0}, {5, 0}};  // Tc 7c: 17, so the dealer stands
constexpr Card kOtherHands[kMaxSeats - 1][2] = {
    {{8, 1}, {6, 1}}, // Td 8d
    {{8, 2}, {6, 2}}, // Th 8h
};

struct Hand {
    int offset; // first hand of this player or the dealer
    bool hero;
};

int firstHand(int hands) { return hands + memory::kArrayHeader; }

// Occupied seats in deal order.
std::vector<Hand> readPlayers(const uint8_t* table) {
    std::vector<Hand> players;
    if (read(table, kSeats) != kMaxSeats || read(table, kDeck) != kDeckSize) return players;
    for (int seat = 0; seat < kMaxSeats; ++seat) {
        const int offset = memory::element(kSeats, kSeatSize, seat);
        const int index = read(table, offset + 4);
        if (!read(table, offset) || index < 0 || index >= kMaxSeats) continue;
        players.push_back({firstHand(memory::element(kPlayers, kPlayerSize, index) + kPlayerHands),
                           seat == read(table, kHeroSeat)});
    }
    return players;
}

std::vector<cards::Wanted> planDeal(const std::vector<Hand>& players) {
    // One card to each seat, then the dealer, twice.
    std::vector<cards::Wanted> deal;
    for (int round = 0; round < 2; ++round) {
        int other = 0;
        for (const Hand& p : players) deal.push_back({p.hero ? kHeroHand[round] : kOtherHands[other++][round], true});
        deal.push_back({kDealerHand[round], true});
    }
    return deal;
}

} // namespace

void blackjack() {
    uint8_t* statics = scripthook::staticsBase(kScript);
    if (!statics) return;
    uint8_t* table = statics + kTable;

    const std::vector<Hand> players = readPlayers(table);
    if (std::none_of(players.begin(), players.end(), [](const Hand& p) { return p.hero; })) return;

    const int dealer = firstHand(kDealerHands);
    const auto cardCount = [&](int hand) { return std::clamp(read(table, hand + kHandCardCount), 0, kMaxHandCards); };
    const bool beforeDeal = read(table, kDeckDrawIndex) == 0 && cardCount(dealer) == 0
        && std::all_of(players.begin(), players.end(), [&](const Hand& p) { return cardCount(p.offset) == 0; });
    if (beforeDeal) cards::stackDeck(table + kDeckCards, kDeckSize, planDeal(players));

    const auto hand = [&](int offset) { return cards::text(table + offset + kHandCards, cardCount(offset)); };
    std::vector<overlay::Line> lines = {{"Dealer  " + hand(dealer)}};
    for (const Hand& p : players)
        lines.push_back({(p.hero ? "You  " : "Player  ") + hand(p.offset),
                         p.hero ? overlay::Style::You : overlay::Style::Opponent});
    overlay::draw(lines);
}

} // namespace games
