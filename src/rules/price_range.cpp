#include "price_range.h"

#include "character.h"
#include "reputation.h"
#include "shops.h"
#include <algorithm>
#include <cstdint>

int rangePrice(const PriceRange& range, const Character& buyer, int reputation, int tax) {
	// s in whole steps, so nothing is rounded before the end: a haggle point is 5 of them, a reputation point 3 or 6.
	constexpr int STEPS = 150;
	static_assert(STEPS % MAX_HAGGLE == 0 && STEPS % (2 * MAX_REPUTATION_PRICE) == 0);
	const int points = std::clamp(reputation, -MAX_REPUTATION_PRICE, MAX_REPUTATION_PRICE);
	const int name = points * STEPS / (points > 0 ? 2 * MAX_REPUTATION_PRICE : MAX_REPUTATION_PRICE);
	const SkillLevel merchant = buyer.skill(Skill::Merchant);
	const bool grandmaster = merchant.level > 0 && merchant.rank == Rank::Grandmaster;
	const int s = grandmaster ? STEPS : std::clamp(haggle(buyer) * STEPS / MAX_HAGGLE + name, -STEPS, STEPS);
	const int span = s >= 0 ? range.base - range.lowest : range.highest - range.base;
	const std::int64_t steps = std::int64_t{range.base} * STEPS - std::int64_t{span} * s;
	return static_cast<int>(steps * (100 + tax) / (std::int64_t{STEPS} * 100));
}
