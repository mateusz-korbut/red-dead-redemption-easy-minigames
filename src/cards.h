#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Card and deck format shared by the poker and blackjack scripts.
namespace cards {

struct Card {
    int32_t rank; // 0..12 = 2..A
    int32_t suit; // 0..3 = clubs, diamonds, hearts, spades

    bool operator==(const Card& o) const { return rank == o.rank && suit == o.suit; }
    bool valid() const { return rank >= 0 && rank < 13 && suit >= 0 && suit < 4; }
};

struct Wanted {
    Card card;
    bool required; // leave the deck alone if this card is missing
};

// Reorders the deck so the wanted cards come first. Never adds or duplicates a card.
// If an optional card is missing, a spare one takes its place.
void stackDeck(uint8_t* deck, int count, const std::vector<Wanted>& wanted);

// For example "As Kd", or "-" if there are no cards.
std::string text(const uint8_t* cards, int count);

} // namespace cards
