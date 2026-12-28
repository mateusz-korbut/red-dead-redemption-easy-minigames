#include "cards.h"

#include "memory.h"

#include <algorithm>
#include <cstring>

namespace cards {
namespace {

constexpr int kMaxDeck = 52;

Card readCard(const uint8_t* cards, int index) { return memory::read<Card>(cards, index * sizeof(Card)); }

} // namespace

void stackDeck(uint8_t* deck, int count, const std::vector<Wanted>& wanted) {
    if (wanted.empty() || count > kMaxDeck || count < static_cast<int>(wanted.size())) return;

    std::vector<Card> rest;
    for (int i = 0; i < count; ++i) {
        const Card card = readCard(deck, i);
        if (!card.valid() || std::find(rest.begin(), rest.end(), card) != rest.end()) return;
        rest.push_back(card);
    }
    const std::vector<Card> current = rest;

    std::vector<bool> found;
    for (const Wanted& w : wanted) {
        const auto it = std::find(rest.begin(), rest.end(), w.card);
        found.push_back(it != rest.end());
        if (it != rest.end()) rest.erase(it);
        else if (w.required) return;
    }

    std::vector<Card> stacked;
    auto spare = rest.begin();
    for (size_t i = 0; i < wanted.size(); ++i) stacked.push_back(found[i] ? wanted[i].card : *spare++);
    stacked.insert(stacked.end(), spare, rest.end());
    if (stacked != current) std::memcpy(deck, stacked.data(), stacked.size() * sizeof(Card));
}

std::string text(const uint8_t* cards, int count) {
    std::string out;
    for (int i = 0; i < count; ++i) {
        const Card card = readCard(cards, i);
        if (!card.valid()) continue;
        if (!out.empty()) out += ' ';
        out += "23456789TJQKA"[card.rank];
        out += "cdhs"[card.suit];
    }
    return out.empty() ? "-" : out;
}

} // namespace cards
