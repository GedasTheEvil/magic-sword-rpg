#ifndef PRICE_RANGE_H
#define PRICE_RANGE_H

// A price between a lowest and a highest one (plan lesson-prices): what a party with no name and no Merchant skill pays
// is the base; the buyer's haggle and a good reputation bring it down, a bad one up. Not a shop's ware: askingPrice
// (shops.h). GL-free; tests/unit/lesson_prices_test.cpp.

struct Character;
struct PriceTerms;

struct PriceRange {
	int lowest = 0, base = 0, highest = 0; // gold; 0 < lowest <= base <= highest
	bool operator==(const PriceRange&) const = default;
};

// What `buyer` pays. s = haggle / MAX_HAGGLE (shops.h), plus reputation / 50 above 0 or reputation / 25 below it (the
// points held within -25 to 25), held within -1 to 1: 1 is the lowest price, 0 the base, -1 the highest, straight lines
// between. A grandmaster of Merchant: the lowest, whatever the reputation. Then `tax` percent on top, then rounded down
// to whole gold.
[[nodiscard]] int rangePrice(const PriceRange& range, const Character& buyer, int reputation, int tax = 0);
// The same on a shop's terms (plan map-items): without a shared tongue FOREIGN_MARKUP percent more, never above the
// highest; a grandmaster of Merchant needs no tongue for the lowest.
[[nodiscard]] int rangePrice(const PriceRange& range, const PriceTerms& terms);

#endif
