#include "indoor.h"
#include "body.h"
#include "links.h"
#include "decor_row.h"
#include "item_row.h"
#include "spell_row.h"
#include "trap_row.h"
#include "map_lines.h"
#include "tables.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <limits>
#include <set>
#include <sstream>

namespace {

constexpr float EPS = 0.001f; // metres: what is closer counts as touching

// `X,Z` into two numbers; false on anything else.
bool parsePair(const std::string& text, float& a, float& b) {
	const size_t comma = text.find(',');
	if (comma == std::string::npos)
		return false;
	const char* begin = text.data();
	const char* mid = begin + comma;
	const char* end = begin + text.size();
	const auto first = std::from_chars(begin, mid, a);
	const auto second = std::from_chars(mid + 1, end, b);
	return first.ec == std::errc{} && first.ptr == mid && second.ec == std::errc{} && second.ptr == end &&
		   std::isfinite(a) && std::isfinite(b);
}

std::string numberText(float v) {
	std::ostringstream out;
	out << v;
	return out.str();
}

std::string pointText(float x, float z) { return numberText(x) + "," + numberText(z); }

// The once-only lines and where they were.
struct Seen {
	int ambient = 0, textures = 0, water = 0;
};

// A slope option `DX,DZ` into `height`; false (with the error) on a bad one.
bool readSlope(const LineReader& r, const char* key, PlanHeight& height, const MapLine& line, MapErrors& errors) {
	const std::string text = r.optionWord(key, "");
	if (text.empty())
		return true;
	if (!parsePair(text, height.dx, height.dz)) {
		errors.add(line.number, std::string(key) + " '" + text + "' is not DX,DZ (rise a metre east and south)");
		return false;
	}
	return true;
}

void readSector(const MapLine& line, IndoorMap& map, MapErrors& errors) {
	const auto poly = std::ranges::find(line.words, "poly");
	if (poly == line.words.end()) {
		errors.add(line.number, "no 'poly X,Z X,Z X,Z ...' at the end of the sector");
		return;
	}
	const MapLine head{line.number, std::vector<std::string>(line.words.begin(), poly)};
	LineReader r(
		head,
		errors,
		"sector ID floor HEIGHT ceil HEIGHT [floor-tex ID] [ceil-tex ID] [wall-tex ID] [floor-slope DX,DZ] "
		"[ceil-slope DX,DZ]"
	);
	Sector s;
	s.line = line.number;
	s.id = r.word(1);
	s.floor.height = r.number(3, "floor");
	s.ceiling.height = r.number(5, "ceil");
	if (!r.ok())
		return;
	s.floorTexture = r.optionWord("floor-tex", "");
	s.ceilingTexture = r.optionWord("ceil-tex", "");
	s.wallTexture = r.optionWord("wall-tex", "");
	if (!readSlope(r, "floor-slope", s.floor, line, errors) || !readSlope(r, "ceil-slope", s.ceiling, line, errors))
		return;
	for (auto w = poly + 1; w != line.words.end(); ++w) {
		PlanPoint p;
		if (!parsePair(*w, p.x, p.z)) {
			errors.add(line.number, "poly point '" + *w + "' is not X,Z");
			return;
		}
		s.points.push_back(p);
	}
	map.sectors.push_back(std::move(s));
}

void readWall(const MapLine& line, IndoorMap& map, MapErrors& errors) {
	LineReader r(line, errors, "wall SECTOR EDGE tex ID [scale S] [offset U,V]");
	WallLook w;
	w.line = line.number;
	w.sector = r.word(1);
	w.edge = r.integer(2, "edge");
	w.texture = r.word(4);
	w.scale = r.optionNumber("scale", 1.f);
	if (!r.ok())
		return;
	const std::string offset = r.optionWord("offset", "0,0");
	if (!parsePair(offset, w.offsetU, w.offsetV))
		errors.add(line.number, "offset '" + offset + "' is not U,V (metres)");
	else if (w.scale <= 0.f)
		errors.add(line.number, "scale must be above 0");
	else
		map.walls.push_back(w);
}

void readLight(const MapLine& line, IndoorMap& map, MapErrors& errors) {
	LineReader r(line, errors, "light X Y Z radius METRES colour R G B [flicker AMOUNT]");
	IndoorLight l;
	l.line = line.number;
	l.x = r.number(1, "x");
	l.y = r.number(2, "y");
	l.z = r.number(3, "z");
	l.radius = r.number(5, "radius");
	l.r = r.number(7, "red");
	l.g = r.number(8, "green");
	l.b = r.number(9, "blue");
	l.flicker = r.optionNumber("flicker", 0.f);
	if (!r.ok())
		return;
	if (l.radius <= 0.f)
		errors.add(line.number, "radius must be above 0");
	else if (l.r < 0.f || l.g < 0.f || l.b < 0.f)
		errors.add(line.number, "colour must be 0 or more");
	else if (l.flicker < 0.f || l.flicker > 1.f)
		errors.add(line.number, "flicker must be 0 to 1");
	else
		map.lights.push_back(l);
}

void readEntrance(const MapLine& line, IndoorMap& map, MapErrors& errors) {
	LineReader r(line, errors, "entrance ID X Y Z [yaw DEG]");
	const Entrance
		e{r.word(1), r.number(2, "x"), r.number(3, "y"), r.number(4, "z"), r.optionNumber("yaw", 0.f), line.number};
	if (r.ok())
		map.entrances.push_back(e);
}

void readDoor(const MapLine& line, IndoorMap& map, MapErrors& errors) {
	const bool exit = line.words[0] == "exit";
	const bool toMap = exit || (line.words.size() > 3 && line.words[3] == "map");
	LineReader r(
		line,
		errors,
		exit	? "exit SECTOR EDGE map REGION [entrance ID]"
		: toMap ? "door SECTOR EDGE map NAME entrance ID"
				: "door SECTOR EDGE screen ID"
	);
	IndoorDoor door{r.word(1), r.integer(2, "edge"), {}, {}, {}, exit, line.number};
	if (!r.ok())
		return;
	if (exit) {
		door.map = r.word(4);
		door.entrance = r.optionWord("entrance", "");
	} else if (toMap) {
		door.map = r.word(4);
		door.entrance = r.word(6);
	} else
		door.screen = r.word(4);
	map.doors.push_back(door);
}

// `mover SECTOR floor|ceil FROM TO speed S trigger use|step|switch [key ITEM] [stay|return SECONDS]` (plan
// map-movers).
void readMover(const MapLine& line, IndoorMap& map, MapErrors& errors) {
	MapLine rest = line;
	const bool stay = rest.words.back() == "stay";
	if (stay)
		rest.words.pop_back();
	LineReader r(
		rest,
		errors,
		"mover SECTOR PART FROM TO speed SPEED trigger TRIGGER [key ITEM] [secret DIFFICULTY] [return SECONDS]"
	);
	IndoorMover m;
	m.line = line.number;
	m.sector = r.word(1);
	m.from = r.number(3, "from");
	m.to = r.number(4, "to");
	m.speed = r.number(6, "speed");
	m.key = r.optionWord("key", "");
	if (r.has("secret")) // plan traps-secret-doors
		m.secret = r.optionInteger("secret", 1);
	if (r.has("return"))
		m.returnSeconds = r.optionNumber("return", 0.f);
	if (!r.ok())
		return;
	const std::string& part = r.word(2);
	const std::string& trigger = r.word(8);
	if (part != "floor" && part != "ceil")
		errors.add(line.number, "the part is floor or ceil, not '" + part + "'");
	else if (trigger != "use" && trigger != "step" && trigger != "switch")
		errors.add(line.number, "the trigger is use, step or switch, not '" + trigger + "'");
	else if (m.speed <= 0.f)
		errors.add(line.number, "speed must be above 0");
	else if (m.returnSeconds && (stay || *m.returnSeconds < 0.f))
		errors.add(line.number, stay ? "stay or return, not both" : "return must be 0 seconds or more");
	else {
		m.part = part == "floor" ? MoverPart::Floor : MoverPart::Ceiling;
		m.trigger = trigger == "use"	? MoverTrigger::Use
					: trigger == "step" ? MoverTrigger::Step
										: MoverTrigger::Switch;
		map.movers.push_back(m);
	}
}

// `trap ID SECTOR KIND DIFFICULTY` (plan traps-secret-doors).
void readTrap(const MapLine& line, IndoorMap& map, MapErrors& errors) {
	LineReader r(line, errors, "trap ID SECTOR KIND DIFFICULTY");
	const IndoorTrap t{r.word(1), r.word(2), r.word(3), r.integer(4, "difficulty"), line.number};
	if (r.ok())
		map.traps.push_back(t);
}

// `switch SECTOR wall EDGE moves SECTOR...` (plan map-movers).
void readSwitch(const MapLine& line, IndoorMap& map, MapErrors& errors) {
	MapLine head = line;
	if (head.words.size() > 6)
		head.words.resize(6);
	LineReader r(head, errors, "switch SECTOR wall EDGE moves SECTOR");
	IndoorSwitch s{r.word(1), r.integer(3, "edge"), {}, line.number};
	if (!r.ok())
		return;
	s.moves.assign(line.words.begin() + 5, line.words.end());
	map.switches.push_back(s);
}

// `mark ID DECOR X Y Z spell SPELL becomes DECOR|none [yaw DEG] [moves SECTOR...] [hint WORDS...]
// [says WORDS...]` (plan fire-proving-grounds).
void readMark(const MapLine& line, IndoorMap& map, MapErrors& errors) {
	IndoorMark m;
	m.line = line.number;
	// The parts at the line's end, each a keyword and its words up to the next one.
	MapLine head = line;
	std::vector<std::string>* part = nullptr;
	std::vector<std::string> hint, says;
	std::erase_if(head.words, [&](const std::string& w) {
		if (w == "moves" || w == "hint" || w == "says") {
			part = w == "moves" ? &m.moves : w == "hint" ? &hint : &says;
			return true;
		}
		if (part != nullptr)
			part->push_back(w);
		return part != nullptr;
	});
	const auto joined = [](const std::vector<std::string>& words) {
		std::string out;
		for (const std::string& w : words)
			out += (out.empty() ? "" : " ") + w;
		return out;
	};
	m.hint = joined(hint);
	m.says = joined(says);
	LineReader r(head, errors, "mark ID DECOR X Y Z spell SPELL becomes DECOR [yaw DEG]");
	m.id = r.word(1);
	m.decor = r.word(2);
	m.x = r.number(3, "x");
	m.y = r.number(4, "y");
	m.z = r.number(5, "z");
	m.spell = r.word(7);
	m.becomes = r.word(9) == "none" ? "" : r.word(9);
	m.yawDeg = r.optionNumber("yaw", 0.f);
	if (r.ok())
		map.marks.push_back(m);
}

void readLine(const MapLine& line, IndoorMap& map, Seen& seen, MapErrors& errors) {
	const std::string& keyword = line.words[0];
	if (readHeaderLine(line, "indoor", map.header, errors))
		return;
	if (keyword == "ambient") {
		LineReader r(line, errors, "ambient LEVEL");
		const float level = r.number(1, "level");
		if (!r.ok() || !firstTime(seen.ambient, line, errors))
			return;
		if (level < 0.f || level > 1.f)
			errors.add(line.number, "ambient must be 0 to 1");
		map.ambient = level;
	} else if (keyword == "water") {
		LineReader r(line, errors, "water HEIGHT");
		const float height = r.number(1, "height");
		if (r.ok() && firstTime(seen.water, line, errors))
			map.water = height;
	} else if (keyword == "textures") {
		LineReader r(line, errors, "textures FLOOR CEIL WALL");
		if (!r.ok() || !firstTime(seen.textures, line, errors))
			return;
		map.floorTexture = r.word(1);
		map.ceilingTexture = r.word(2);
		map.wallTexture = r.word(3);
	} else if (keyword == "sector")
		readSector(line, map, errors);
	else if (keyword == "wall")
		readWall(line, map, errors);
	else if (keyword == "light")
		readLight(line, map, errors);
	else if (keyword == "decor") {
		if (const std::optional<PlacedDecor> d = readPlacedDecor(line, true, errors))
			map.decor.push_back(*d);
	} else if (keyword == "item") {
		if (std::optional<LyingItem> item = readLyingItem(line, true, errors))
			map.items.push_back(std::move(*item));
	} else if (keyword == "chest") {
		if (std::optional<PlacedChest> chest = readPlacedChest(line, true, errors))
			map.chests.push_back(std::move(*chest));
	} else if (keyword == "monster") {
		if (const std::optional<PlacedMonster> m = readPlacedMonster(line, true, errors))
			map.monsters.push_back(*m);
	} else if (keyword == "entrance")
		readEntrance(line, map, errors);
	else if (keyword == "door" || keyword == "exit")
		readDoor(line, map, errors);
	else if (keyword == "mover")
		readMover(line, map, errors);
	else if (keyword == "switch")
		readSwitch(line, map, errors);
	else if (keyword == "mark")
		readMark(line, map, errors);
	else if (keyword == "trap")
		readTrap(line, map, errors);
	else
		errors.add(line.number, "unknown keyword '" + keyword + "'");
}

// --- Plan geometry ---

float cross(PlanPoint o, PlanPoint a, PlanPoint b) { return (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x); }

float distanceToSegment(PlanPoint p, PlanPoint a, PlanPoint b) {
	const float dx = b.x - a.x, dz = b.z - a.z;
	const float len2 = dx * dx + dz * dz;
	const float t = len2 > 0.f ? std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / len2, 0.f, 1.f) : 0.f;
	return std::hypot(p.x - (a.x + t * dx), p.z - (a.z + t * dz));
}

bool onBoundary(const std::vector<PlanPoint>& points, PlanPoint p) {
	for (size_t i = 0; i < points.size(); i++)
		if (distanceToSegment(p, points[i], points[(i + 1) % points.size()]) <= EPS)
			return true;
	return false;
}

// Ray casting: the boundary may count either way.
bool rayInside(const std::vector<PlanPoint>& points, PlanPoint p) {
	bool in = false;
	for (size_t i = 0, j = points.size() - 1; i < points.size(); j = i++) {
		const PlanPoint a = points[i], b = points[j];
		if ((a.z > p.z) != (b.z > p.z) && p.x < (b.x - a.x) * (p.z - a.z) / (b.z - a.z) + a.x)
			in = !in;
	}
	return in;
}

bool strictlyInside(const std::vector<PlanPoint>& points, PlanPoint p) {
	return !onBoundary(points, p) && rayInside(points, p);
}

// Where two segments cross at one point inside both (not at an end, not along each other).
std::optional<PlanPoint> properCrossing(PlanPoint a, PlanPoint b, PlanPoint c, PlanPoint d) {
	const float d1 = cross(a, b, c), d2 = cross(a, b, d), d3 = cross(c, d, a), d4 = cross(c, d, b);
	const float scale = std::max(EPS, std::hypot(b.x - a.x, b.z - a.z) * EPS);
	auto apart = [scale](float p, float q) { return (p > scale && q < -scale) || (p < -scale && q > scale); };
	if (!apart(d1, d2) || !apart(d3, d4))
		return std::nullopt;
	const float t = d3 / (d3 - d4);
	return PlanPoint{a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t};
}

// Whether segments ab and cd share any point.
bool touches(PlanPoint a, PlanPoint b, PlanPoint c, PlanPoint d) {
	return properCrossing(a, b, c, d) || distanceToSegment(a, c, d) <= EPS || distanceToSegment(b, c, d) <= EPS ||
		   distanceToSegment(c, a, b) <= EPS || distanceToSegment(d, a, b) <= EPS;
}

struct Box {
	float x0 = 0.f, z0 = 0.f, x1 = 0.f, z1 = 0.f;
};

Box boxOf(const std::vector<PlanPoint>& points) {
	Box b{points[0].x, points[0].z, points[0].x, points[0].z};
	for (const PlanPoint& p : points) {
		b.x0 = std::min(b.x0, p.x);
		b.z0 = std::min(b.z0, p.z);
		b.x1 = std::max(b.x1, p.x);
		b.z1 = std::max(b.z1, p.z);
	}
	return b;
}

// The volumes' overlap at a plan point: how far the two height ranges share, below 0 when apart.
float thickness(const Sector& a, const Sector& b, PlanPoint p) {
	return std::min(a.ceilingAt(p.x, p.z), b.ceilingAt(p.x, p.z)) - std::max(a.floorAt(p.x, p.z), b.floorAt(p.x, p.z));
}

// The points of a that may witness its plan overlap with b: true when the interiors overlap.
bool collectWitnesses(const Sector& a, const Sector& b, std::vector<PlanPoint>& out) {
	bool overlap = false;
	for (const PlanPoint& v : a.points) {
		if (strictlyInside(b.points, v))
			overlap = true;
		if (b.contains(v.x, v.z))
			out.push_back(v);
	}
	const std::vector<int> tris = triangulate(a.points);
	for (size_t t = 0; t + 2 < tris.size(); t += 3) {
		const PlanPoint p0 = a.points[static_cast<size_t>(tris[t])];
		const PlanPoint p1 = a.points[static_cast<size_t>(tris[t + 1])];
		const PlanPoint p2 = a.points[static_cast<size_t>(tris[t + 2])];
		const PlanPoint c{(p0.x + p1.x + p2.x) / 3.f, (p0.z + p1.z + p2.z) / 3.f};
		if (strictlyInside(b.points, c)) {
			overlap = true;
			out.push_back(c);
		}
	}
	return overlap;
}

bool polygonOk(const Sector& s, MapErrors& errors) {
	if (s.points.size() < 3) {
		errors.add(s.line, "sector " + s.id + " has " + std::to_string(s.points.size()) + " points, not 3 or more");
		return false;
	}
	for (size_t i = 0; i < s.points.size(); i++)
		if (s.points[i] == s.edgeEnd(i)) {
			errors.add(s.line, "sector " + s.id + " has point " + pointText(s.points[i].x, s.points[i].z) + " twice");
			return false;
		}
	if (crossesItself(s.points)) {
		errors.add(s.line, "sector " + s.id + "'s polygon crosses itself");
		return false;
	}
	const float area = signedArea2(s.points);
	if (std::abs(area) <= EPS) {
		errors.add(s.line, "sector " + s.id + " has no area");
		return false;
	}
	if (area < 0.f) {
		errors.add(
			s.line,
			"sector " + s.id + " is wound anticlockwise: list its points clockwise, seen from above with north up"
		);
		return false;
	}
	for (const PlanPoint& p : s.points)
		if (s.floorAt(p.x, p.z) >= s.ceilingAt(p.x, p.z) - EPS) {
			errors.add(s.line, "sector " + s.id + "'s floor is not under its ceiling at " + pointText(p.x, p.z));
			return false;
		}
	return true;
}

void needTexture(const Tables& tables, const std::string& id, int line, MapErrors& errors) {
	if (tables.texture(id) == nullptr)
		errors.add(line, "unknown texture '" + id + "' (not in textures.tsv)");
}

// A `wall` or `door` line's sector and edge.
// The water no deeper than the party wades (plan bog-cave): a floor is lowest at a corner.
void checkWater(const IndoorMap& map, const Sector& s, MapErrors& errors) {
	for (const PlanPoint& p : s.points)
		if (const float deep = map.water.value_or(0.f) - s.floorAt(p.x, p.z);
			map.water && deep > BodyTuning::WADE_DEPTH + EPS) {
			errors.add(
				s.line,
				"sector " + s.id + " is " + numberText(deep) + " m under water at " + pointText(p.x, p.z) +
					": too deep to wade"
			);
			return;
		}
}

void checkEdge(const IndoorMap& map, const std::string& sector, int edge, int line, MapErrors& errors) {
	const Sector* s = map.sector(sector);
	if (s == nullptr)
		errors.add(line, "no sector '" + sector + "'");
	else if (edge < 0 || static_cast<size_t>(edge) >= s->points.size())
		errors.add(
			line,
			"sector " + sector + " has edges 0 to " + std::to_string(s->points.size() - 1) + ", not " +
				std::to_string(edge)
		);
}

void checkTextures(const IndoorMap& map, const Tables& tables, MapErrors& errors) {
	for (const Sector& s : map.sectors) {
		needTexture(tables, s.floorTexture.empty() ? map.floorTexture : s.floorTexture, s.line, errors);
		needTexture(tables, s.ceilingTexture.empty() ? map.ceilingTexture : s.ceilingTexture, s.line, errors);
		needTexture(tables, s.wallTexture.empty() ? map.wallTexture : s.wallTexture, s.line, errors);
	}
	for (const WallLook& w : map.walls) {
		needTexture(tables, w.texture, w.line, errors);
		checkEdge(map, w.sector, w.edge, w.line, errors);
	}
}

void checkInside(
	const IndoorMap& map,
	float x,
	float y,
	float z,
	int line,
	const std::string& what,
	MapErrors& errors
) {
	if (map.sectorHolding(x, y, z) < 0)
		errors.add(line, what + " at " + pointText(x, z) + " height " + numberText(y) + " is in no sector");
}

template <typename Thing> void checkUnique(const std::vector<Thing>& things, const char* what, MapErrors& errors) {
	std::set<std::string> ids;
	for (const Thing& t : things)
		if (!ids.insert(t.id).second)
			errors.add(t.line, std::string(what) + " '" + t.id + "' again");
}

// The sector with the mover's surface at `height`.
Sector movedTo(const Sector& s, MoverPart part, float height) {
	Sector moved = s;
	(part == MoverPart::Floor ? moved.floor : moved.ceiling).height = height;
	return moved;
}

// A mover's sector, its ends against the other surface and the other sectors, its key (plan map-movers).
void checkMover(const IndoorMap& map, const Tables& tables, const IndoorMover& m, MapErrors& errors) {
	const int index = map.sectorIndex(m.sector);
	if (index < 0) {
		errors.add(m.line, "no sector '" + m.sector + "'");
		return;
	}
	for (const IndoorMover& other : map.movers)
		if (&other != &m && other.sector == m.sector && other.part == m.part && other.line < m.line)
			errors.add(
				m.line,
				"sector " + m.sector + "'s " + (m.part == MoverPart::Floor ? "floor" : "ceiling") +
					" has a mover already (line " + std::to_string(other.line) + ")"
			);
	if (!m.key.empty() && tables.item(m.key) == nullptr)
		errors.add(m.line, "unknown key item '" + m.key + "' (not in items/*.tsv)");
	const Sector& s = map.sectors[static_cast<size_t>(index)];
	if (s.points.size() < 3 || crossesItself(s.points))
		return; // checkIndoor reports the polygon
	for (const float height : {m.from, m.to}) {
		const Sector moved = movedTo(s, m.part, height);
		for (const PlanPoint& p : moved.points)
			if (moved.floorAt(p.x, p.z) > moved.ceilingAt(p.x, p.z) + EPS) {
				errors.add(
					m.line,
					"at " + numberText(height) + " sector " + m.sector + "'s floor is over its ceiling at " +
						pointText(p.x, p.z)
				);
				return;
			}
		for (const Sector& other : map.sectors)
			if (other.id != s.id && other.points.size() >= 3 && !crossesItself(other.points))
				if (const auto p = volumeOverlap(moved, other)) {
					errors.add(
						m.line,
						"at " + numberText(height) + " sector " + m.sector + "'s volume intersects sector " + other.id +
							"'s (line " + std::to_string(other.line) + ") at " + pointText(p->x, p->z)
					);
					return;
				}
	}
}

void checkSwitch(const IndoorMap& map, const IndoorSwitch& s, MapErrors& errors) {
	checkEdge(map, s.sector, s.edge, s.line, errors);
	for (const std::string& id : s.moves)
		if (std::ranges::find(map.movers, id, &IndoorMover::sector) == map.movers.end())
			errors.add(s.line, "sector '" + id + "' has no mover");
}

// plan traps-secret-doors: a floor trap on a sector that is no door or lift, dry, small enough for its plate to tell.
void checkFloorTrap(const IndoorMap& map, const Tables& tables, const IndoorTrap& t, MapErrors& errors) {
	constexpr float WIDEST = 1.6f;
	checkTrap(t.trap, t.difficulty, t.line, tables, errors);
	if (const TrapRow* row = tables.trap(t.trap); row != nullptr && !row->party)
		errors.add(t.line, "trap '" + t.trap + "' hits who opens a chest: not one for a floor");
	const Sector* s = map.sector(t.sector);
	if (s == nullptr) {
		errors.add(t.line, "unknown sector '" + t.sector + "'");
		return;
	}
	if (std::ranges::contains(map.movers, t.sector, &IndoorMover::sector))
		errors.add(t.line, "sector '" + t.sector + "' moves: no trap on it");
	const Box box = boxOf(s->points);
	if (box.x1 - box.x0 > WIDEST || box.z1 - box.z0 > WIDEST)
		errors.add(t.line, "sector '" + t.sector + "' is wider than the trap's plate: 1.6 m at most");
	for (const PlanPoint& p : s->points)
		if (map.water && s->floorAt(p.x, p.z) < *map.water) {
			errors.add(t.line, "trap " + t.id + " lies under the water");
			break;
		}
}

// plan traps-secret-doors: a plain door that only opens, its faces the size of the crack drawn round them.
void checkSecretDoor(const IndoorMap& map, const IndoorMover& m, MapErrors& errors) {
	constexpr float SLACK = 0.02f;
	if (const int difficulty = m.secret.value_or(0); difficulty < 1 || difficulty > MAX_DIFFICULTY)
		errors.add(m.line, "a difficulty is 1 to " + std::to_string(MAX_DIFFICULTY));
	if (m.part != MoverPart::Ceiling || m.trigger != MoverTrigger::Use || !m.key.empty() || m.returnSeconds)
		errors.add(m.line, "a secret door is a ceiling with trigger use, without a key and return");
	if (std::abs(m.to - m.from - SECRET_HEIGHT) > SLACK)
		errors.add(m.line, "a secret door opens 2.1 m high");
	const Sector* own = map.sector(m.sector);
	for (const Sector& s : map.sectors)
		for (size_t e = 0; own != nullptr && &s != own && e < s.points.size(); e++)
			if (const PlanPoint a = s.points[e], b = s.edgeEnd(e);
				s.joinsAt(e, *own) && std::abs(std::hypot(b.x - a.x, b.z - a.z) - SECRET_WIDTH) > SLACK)
				errors.add(
					m.line,
					"a secret door is 1.6 m wide (sector " + s.id + "'s edge " + std::to_string(e) + ")"
				);
}

// plan dungeon-chests: a chest stands on a dry floor.
void checkChest(const IndoorMap& map, const PlacedChest& c, MapErrors& errors) {
	constexpr float OFF_FLOOR = 0.1f; // its feet go under a sloping floor (chests.py)
	const int at = map.sectorUnder(c.x, c.y, c.z, OFF_FLOOR);
	if (at < 0) {
		errors.add(c.line, "chest " + c.id + " is in no sector");
		return;
	}
	const float floor = map.sectors[static_cast<size_t>(at)].floorAt(c.x, c.z);
	if (std::abs(floor - c.y) > OFF_FLOOR)
		errors.add(c.line, "chest " + c.id + " does not stand on the floor (at " + std::to_string(floor) + " there)");
	if (map.water && floor < *map.water)
		errors.add(c.line, "chest " + c.id + " stands in the water");
}

// A mark's decor: a row whose box the table names (the marks' boxes are read without the models).
void checkMarkDecor(const Tables& tables, const std::string& id, int line, MapErrors& errors) {
	const DecorRow* row = tables.decorRow(id);
	if (row == nullptr)
		errors.add(line, "unknown decor '" + id + "' (not in decor.tsv)");
	else if (row->box.solid && row->box.boxes.empty())
		errors.add(line, "a mark's decor needs its box in decor.tsv: '" + id + "' has none");
}

// plan fire-proving-grounds: a mark never leaves the party stuck. Its doors only open, and a party without the spell
// can buy a scroll of it.
void checkMark(const IndoorMap& map, const Tables& tables, const IndoorMark& m, MapErrors& errors) {
	checkMarkDecor(tables, m.decor, m.line, errors);
	if (const DecorRow* row = tables.decorRow(m.decor); row != nullptr && !row->box.solid)
		errors.add(m.line, "nothing to hit: decor '" + m.decor + "' has no box");
	if (!m.becomes.empty())
		checkMarkDecor(tables, m.becomes, m.line, errors);
	checkInside(map, m.x, m.y, m.z, m.line, "mark " + m.id, errors);
	const SpellRow* spell = tables.spell(m.spell);
	if (spell == nullptr)
		errors.add(m.line, "unknown spell '" + m.spell + "' (not in spells.tsv)");
	else if (spell->effect != SpellEffect::Bolt && spell->effect != SpellEffect::Sparks)
		errors.add(m.line, "spell '" + m.spell + "' has no missile to hit a mark with (a bolt or sparks)");
	else if (std::ranges::none_of(tables.items, [&](const ItemRow& item) { return item.casts == m.spell; }))
		errors.add(m.line, "no scroll casts '" + m.spell + "': a party without the spell is stuck");
	for (const std::string& id : m.moves) {
		const auto mover = std::ranges::find(map.movers, id, &IndoorMover::sector);
		if (mover == map.movers.end())
			errors.add(m.line, "sector '" + id + "' has no mover");
		else if (mover->part != MoverPart::Ceiling || mover->to <= mover->from || mover->returnSeconds ||
				 mover->trigger != MoverTrigger::Switch || !mover->key.empty())
			errors.add(
				m.line,
				"sector '" + id + "' must be a door that stays open: ceil, rising, trigger switch, no key"
			);
		else if (std::ranges::any_of(map.switches, [&](const IndoorSwitch& s) {
					 return std::ranges::contains(s.moves, id);
				 }))
			errors.add(m.line, "sector '" + id + "' is a switch's too: it could shut behind the party");
	}
}

} // namespace

bool Sector::contains(float x, float z) const {
	// Every sector is asked for every point: the ones wholly to one side of it are out before the exact test (plan
	// fight-sim: a fight indoors three times as fast).
	bool west = false, east = false, north = false, south = false;
	for (const PlanPoint& c : points) {
		west |= c.x <= x + EPS;
		east |= c.x >= x - EPS;
		north |= c.z <= z + EPS;
		south |= c.z >= z - EPS;
	}
	if (!(west && east && north && south))
		return false;
	const PlanPoint p{x, z};
	return onBoundary(points, p) || rayInside(points, p);
}

bool Sector::joinsAt(size_t e, const Sector& other) const {
	const PlanPoint a = points[e], b = edgeEnd(e);
	for (size_t f = 0; f < other.points.size(); f++)
		if (other.points[f] == b && other.edgeEnd(f) == a)
			return true;
	return false;
}

const Sector* IndoorMap::sector(std::string_view id) const {
	const auto it = std::ranges::find(sectors, id, &Sector::id);
	return it == sectors.end() ? nullptr : &*it;
}

int IndoorMap::sectorIndex(std::string_view id) const {
	const auto it = std::ranges::find(sectors, id, &Sector::id);
	return it == sectors.end() ? -1 : static_cast<int>(it - sectors.begin());
}

const Entrance* IndoorMap::entrance(std::string_view id) const {
	const auto it = std::ranges::find(entrances, id, &Entrance::id);
	return it == entrances.end() ? nullptr : &*it;
}

int IndoorMap::sectorHolding(float x, float y, float z) const {
	for (size_t i = 0; i < sectors.size(); i++) {
		const Sector& s = sectors[i];
		if (s.points.size() >= 3 && s.contains(x, z) && y >= s.floorAt(x, z) - EPS && y <= s.ceilingAt(x, z) + EPS)
			return static_cast<int>(i);
	}
	return -1;
}

int IndoorMap::sectorUnder(float x, float y, float z, float reach) const {
	int best = -1;
	float bestFloor = 0.f;
	for (size_t i = 0; i < sectors.size(); i++) {
		const Sector& s = sectors[i];
		if (s.points.size() < 3 || !s.contains(x, z))
			continue;
		const float floor = s.floorAt(x, z);
		if (floor <= y + reach && (best < 0 || floor > bestFloor)) {
			best = static_cast<int>(i);
			bestFloor = floor;
		}
	}
	return best;
}

float signedArea2(const std::vector<PlanPoint>& points) {
	float sum = 0.f;
	for (size_t i = 0; i < points.size(); i++) {
		const PlanPoint a = points[i], b = points[(i + 1) % points.size()];
		sum += a.x * b.z - b.x * a.z;
	}
	return sum;
}

bool crossesItself(const std::vector<PlanPoint>& points) {
	const size_t n = points.size();
	for (size_t i = 0; i < n; i++)
		for (size_t j = i + 2; j < n; j++) {
			if (i == 0 && j == n - 1)
				continue; // neighbours round the end
			if (touches(points[i], points[(i + 1) % n], points[j], points[(j + 1) % n]))
				return true;
		}
	return false;
}

std::vector<int> triangulate(const std::vector<PlanPoint>& points) {
	std::vector<int> left(points.size());
	for (size_t i = 0; i < left.size(); i++)
		left[i] = static_cast<int>(i);
	std::vector<int> out;
	auto at = [&](int i) { return points[static_cast<size_t>(i)]; };
	while (left.size() > 3) {
		bool cut = false;
		for (size_t k = 0; k < left.size() && !cut; k++) {
			const int a = left[(k + left.size() - 1) % left.size()], b = left[k], c = left[(k + 1) % left.size()];
			if (cross(at(a), at(b), at(c)) <= 0.f)
				continue; // reflex (or flat): no ear
			bool empty = true;
			for (const int o : left)
				if (o != a && o != b && o != c && cross(at(a), at(b), at(o)) >= 0.f &&
					cross(at(b), at(c), at(o)) >= 0.f && cross(at(c), at(a), at(o)) >= 0.f)
					empty = false;
			if (!empty)
				continue;
			out.insert(out.end(), {a, b, c});
			left.erase(left.begin() + static_cast<std::ptrdiff_t>(k));
			cut = true;
		}
		if (!cut)
			return out; // not a simple clockwise polygon: checkIndoor reports it
	}
	if (left.size() == 3)
		out.insert(out.end(), left.begin(), left.end());
	return out;
}

std::optional<PlanPoint> volumeOverlap(const Sector& a, const Sector& b) {
	const Box ba = boxOf(a.points), bb = boxOf(b.points);
	if (ba.x1 <= bb.x0 + EPS || bb.x1 <= ba.x0 + EPS || ba.z1 <= bb.z0 + EPS || bb.z1 <= ba.z0 + EPS)
		return std::nullopt;
	std::vector<PlanPoint> witnesses;
	bool overlap = false;
	for (size_t i = 0; i < a.points.size(); i++)
		for (size_t j = 0; j < b.points.size(); j++)
			if (const auto p = properCrossing(a.points[i], a.edgeEnd(i), b.points[j], b.edgeEnd(j))) {
				overlap = true;
				witnesses.push_back(*p);
			}
	overlap = collectWitnesses(a, b, witnesses) || overlap;
	overlap = collectWitnesses(b, a, witnesses) || overlap;
	if (!overlap)
		return std::nullopt;
	// The thickness is concave over the overlap: between two witnesses it can peak, so their midpoints count too.
	const size_t corners = witnesses.size();
	for (size_t i = 0; i < corners; i++)
		for (size_t j = i + 1; j < corners; j++) {
			const PlanPoint m{(witnesses[i].x + witnesses[j].x) / 2.f, (witnesses[i].z + witnesses[j].z) / 2.f};
			if (a.contains(m.x, m.z) && b.contains(m.x, m.z))
				witnesses.push_back(m);
		}
	float best = EPS;
	std::optional<PlanPoint> at;
	for (const PlanPoint& p : witnesses)
		if (const float t = thickness(a, b, p); t > best) {
			best = t;
			at = p;
		}
	return at;
}

IndoorMap parseIndoorText(std::string_view text, MapErrors& errors) {
	IndoorMap map;
	Seen seen;
	for (const MapLine& line : splitMapLines(text))
		readLine(line, map, seen, errors);
	checkLineIds(map.monsters, errors); // plan game-state-complete
	checkLineIds(map.items, errors);
	if (map.header.name.line == 0)
		errors.addFile("no 'indoor NAME' line");
	if (seen.textures == 0)
		errors.addFile("no 'textures FLOOR CEIL WALL' line");
	return map;
}

void checkIndoor(const IndoorMap& map, const Tables& tables, MapErrors& errors) {
	checkFaction(map.header, tables, errors);
	checkUnique(map.sectors, "sector", errors);
	checkUnique(map.entrances, "entrance", errors);
	std::vector<bool> good(map.sectors.size());
	for (size_t i = 0; i < map.sectors.size(); i++)
		good[i] = polygonOk(map.sectors[i], errors);
	for (size_t i = 0; i < map.sectors.size(); i++)
		for (size_t j = i + 1; j < map.sectors.size() && good[i]; j++) {
			if (!good[j])
				continue;
			const Sector &a = map.sectors[i], &b = map.sectors[j];
			if (const auto p = volumeOverlap(a, b))
				errors.add(
					b.line,
					"sector " + b.id + "'s volume intersects sector " + a.id + "'s (line " + std::to_string(a.line) +
						") at " + pointText(p->x, p->z)
				);
		}
	for (size_t i = 0; i < map.sectors.size(); i++)
		if (good[i])
			checkWater(map, map.sectors[i], errors);
	checkTextures(map, tables, errors);
	for (const IndoorLight& l : map.lights)
		checkInside(map, l.x, l.y, l.z, l.line, "the light", errors);
	for (const PlacedDecor& d : map.decor) {
		if (tables.decorRow(d.id) == nullptr)
			errors.add(d.line, "unknown decor '" + d.id + "' (not in decor.tsv)");
		checkInside(map, d.x, d.y, d.z, d.line, "decor " + d.id, errors);
	}
	checkLyingItems(map.items, tables, errors); // plan promotion-quests
	for (const LyingItem& i : map.items)
		checkInside(map, i.x, i.y, i.z, i.line, "item " + i.item, errors);
	checkChests(map.chests, tables, errors); // plan dungeon-chests
	for (const PlacedChest& c : map.chests)
		checkChest(map, c, errors);
	for (const PlacedMonster& m : map.monsters) {
		if (tables.monster(m.id) == nullptr)
			errors.add(m.line, "unknown monster '" + m.id + "' (not in monsters.tsv)");
		checkInside(map, m.x, m.y, m.z, m.line, "monster " + m.id, errors);
	}
	for (const Entrance& e : map.entrances)
		checkInside(map, e.x, e.y, e.z, e.line, "entrance " + e.id, errors);
	if (map.entrances.empty())
		errors.addFile("no 'entrance ID X Y Z' line");
	for (const IndoorDoor& d : map.doors)
		checkEdge(map, d.sector, d.edge, d.line, errors);
	for (const IndoorMover& m : map.movers)
		checkMover(map, tables, m, errors);
	for (const IndoorSwitch& s : map.switches)
		checkSwitch(map, s, errors);
	checkUnique(map.marks, "mark", errors);
	for (const IndoorMark& m : map.marks)
		checkMark(map, tables, m, errors);
	checkUnique(map.traps, "trap", errors);
	for (const IndoorTrap& t : map.traps)
		checkFloorTrap(map, tables, t, errors);
	for (const IndoorMover& m : map.movers)
		if (m.secret)
			checkSecretDoor(map, m, errors);
}

void inheritFromExit(IndoorMap& map, const std::string& dir) {
	const auto exit = std::ranges::find_if(map.doors, [](const IndoorDoor& d) { return d.exit; });
	if (exit == map.doors.end())
		return;
	std::ifstream in(siblingMap(dir, exit->map) + "/region.map");
	if (!in)
		return; // the checker reports an exit to no region
	std::stringstream source;
	source << in.rdbuf();
	inheritHeader(map.header, readMapHeader(source.str(), "region"));
}

std::optional<IndoorMap> loadIndoor(const std::string& dir, const Tables& tables, std::vector<std::string>& errors) {
	const std::string path = dir + "/indoor.map";
	MapErrors fileErrors(path);
	std::ifstream in(path);
	if (!in) {
		errors.push_back("cannot read " + path);
		return std::nullopt;
	}
	std::stringstream source;
	source << in.rdbuf();
	IndoorMap map = parseIndoorText(source.str(), fileErrors);
	checkIndoor(map, tables, fileErrors);
	inheritFromExit(map, dir);
	errors.insert(errors.end(), fileErrors.all().begin(), fileErrors.all().end());
	if (!fileErrors.empty())
		return std::nullopt;
	return map;
}
