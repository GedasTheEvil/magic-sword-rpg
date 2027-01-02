#include "price_range.h"

#include "character.h"
#include "reputation.h"
#include "shops.h"
#include <algorithm>
#include <cstdint>

namespace {

// What `haggle` and `reputation` make of it, `percent` of that, rounded down to whole gold.
int priceAt(const PriceRange& range, int haggle, bool grandmaster, int reputation, int percent) {
	// s in whole steps, so nothing is rounded before the end: a haggle point is 5 of them, a reputation point 3 or 6.
	constexpr int STEPS = 150;
	static_assert(STEPS % MAX_HAGGLE == 0 && STEPS % (2 * MAX_REPUTATION_PRICE) == 0);
	const int points = std::clamp(reputation, -MAX_REPUTATION_PRICE, MAX_REPUTATION_PRICE);
	const int name = points * STEPS / (points > 0 ? 2 * MAX_REPUTATION_PRICE : MAX_REPUTATION_PRICE);
	const int s = grandmaster ? STEPS : std::clamp(haggle * STEPS / MAX_HAGGLE + name, -STEPS, STEPS);
	const int span = s >= 0 ? range.base - range.lowest : range.highest - range.base;
	const std::int64_t steps = std::int64_t{range.base} * STEPS - std::int64_t{span} * s;
	return static_cast<int>(steps * percent / (std::int64_t{STEPS} * 100));
}

} // namespace

int rangePrice(const PriceRange& range, const Character& buyer, int reputation, int tax) {
	const PriceTerms terms = priceTerms(buyer);
	return priceAt(range, terms.haggle, terms.grandmaster, reputation, 100 + tax);
}

int rangePrice(const PriceRange& range, const PriceTerms& terms) {
	const bool dearer = terms.tongue == Tongue::Foreign && !terms.grandmaster;
	const int price =
		priceAt(range, terms.haggle, terms.grandmaster, terms.reputation, dearer ? 100 + FOREIGN_MARKUP : 100);
	return std::min(price, range.highest);
}
