#ifndef LIGHTING_H
#define LIGHTING_H

#include <cstdint>
#include "../model/detail_map.h"
#include "gl/batch.h"
#include "gl/default_shaders.h"

// Per-pixel point lights, and outdoors a sun, over an ambient for the gameplay scene (the world shader, GLSL 330 core:
// texture x vertex colour x (ambient + lights); plan gl-core-world). Plain lighting only: no toon shading, ever
// (design.md, Art).
//
// Per frame: begin() -> add() lights -> commit() -> draw the scene -> end(). add() takes positions in the
// current modelview's local space, so callers can add lights from inside their own transforms.
// begin() reads the projection (gProj): an orthographic one (the inventory's models) is lit with the eye along -z.
// A draw lit by it: Batch with `program = Lighting::use`, or a model's Show.
namespace Lighting {

constexpr int MAX_LIGHTS = 16; // the nearest drawn; the shader's array (the map checker warns where more meet)

struct LightDef {
	float r, g, b;
	float radius; // world units, the light is zero beyond it
	float flicker; // 0 = steady, 1 = strong fire flicker
	// How dark the models' shadows from its light are (plan model-shadows, Shadows: Realistic), 0 none: full for the
	// fixed flames and the daylight; half for the player's own light (a lantern's: what is held near it would black out
	// half the wall); none from a burning body or a shot.
	float shadow = 0.f;
};

// A burning body by its burn tier, weak to strong (plan fire-burn-tiers): dim and small, as before, bright and wide.
constexpr LightDef BURNING[3] =
	{{1.f, 0.6f, 0.28f, 50.f, 0.5f}, {1.f, 0.55f, 0.2f, 80.f, 0.7f}, {1.f, 0.45f, 0.15f, 120.f, 0.9f}};
constexpr LightDef PLAYER = {0.85f, 0.7f, 0.52f, 95.f, 0.f, 0.8f};
constexpr LightDef TORCH = {1.0f, 0.62f, 0.28f, 115.f, 0.6f, 1.f};
constexpr LightDef BRAZIER = {1.0f, 0.55f, 0.22f, 140.f, 0.8f, 1.f};
constexpr LightDef OIL_LAMP = {1.0f, 0.68f, 0.35f, 60.f, 0.5f, 1.f};
constexpr LightDef LIGHT_SHAFT = {0.9f, 0.78f, 0.55f, 80.f, 0.f, 1.f}; // daylight through a crack (plan desert-chapter)
constexpr LightDef SUNBEAM =
	{1.0f, 0.86f, 0.6f, 75.f, 0.f, 1.f}; // a beam of sunlight, a lit sun disc (plan sunlight-mirrors)

// The air of the level's zone (plan zone-looks, ZoneLook): the light where no lamp reaches, the haze far away.
struct Atmosphere {
	float ambient[3] = {0.09f, 0.085f, 0.1f};
	float fog[3] = {0.f, 0.f, 0.f};
	float fogDensity = 0.f; // per world unit past fogStart; 0: none
	float fogStart = 0.f; // eye distance
	// The morning mist (plan morning-mist): its density at its foot (world height mistFoot), per world unit; 0: none.
	float mist = 0.f;
	float mistFoot = 0.f;
	float mistColour[3] = {0.f, 0.f, 0.f};
	// The sun (plan outdoor-lighting): a directional light from sunDir (world space, towards the sun, turned into the
	// eye's at begin), sun its colour; black: none (indoors).
	float sunDir[3] = {0.f, 1.f, 0.f};
	float sun[3] = {0.f, 0.f, 0.f};
};

// Per frame, before begin(): the atmosphere the next frames are drawn in.
void setAtmosphere(const Atmosphere& air);

// The edge zone (plan camera-zoom): with the camera pulled back, what lies outside the frame the 1x camera would show
// is seen but dimmed, as side vision. Window pixels, y up; the lit draws dim by `dim` (0..1) past the frame, eased in
// over `fade` pixels. dim 0: none.
struct EdgeZone {
	float left = 0.f, bottom = 0.f, right = 0.f, top = 0.f;
	float fade = 1.f;
	float dim = 0.f;
};
// Per frame, before begin(); end() clears it.
void setEdgeZone(const EdgeZone& zone);
// While set (between begin and end), the lit draws are not dimmed in the edge zone: the monsters, their tells and
// shots stay readable at the screen's edge.
void setEdgeExempt(bool on);

void begin();
void add(float x, float y, float z, const LightDef& def, uint32_t seed);
void commit();
void end();
// Between begin and end.
[[nodiscard]] bool active();
// The world's batch (plan gl-core-world): its program is use(), its current colour, normal and texture coordinate are
// the world's (as GL's current values were): a model's Show draws in its current colour too.
Batch& batch();
// Batch::Program for a lit draw (plan gl-core-world): binds the world shader with the frame's lights, the toggles
// below, style.tint and the matrices; outside begin..end the default program of style (texture times colour).
bool use(const DefaultShader::Style& style, const Mat4& projection, const Mat4& modelView);

// Draws without lighting (texture x colour) while set: flames, portals, overlays.
void setEmissive(bool on);
// While line.backEdges is set, the lit draws show only their back faces' edges, line.width pixels wide (a model's
// outline, WideLines::LineStyle); a default LineStyle ends it.
void setOutline(const WideLines::LineStyle& line);
// The haze an emissive draw gets (plan gl-core-foundation): a ported draw with the default programs (Batch) takes it
// from here. None while the shader is off.
DefaultShader::Fog emissiveFog();

// Metal shine (plan metallic-shading) while set: the bound texture's alpha is a metal mask (255 matte, lower more
// metal), not see-through; the draw's alpha is the colour's alone. The models set it (AnimatedModel::Show).
void setMetalMask(bool on);
// The model's normals are drawn as they are, never turned to the eye (plan animal-models: a fur card carries the normal
// of the skin under it, so the tufts on the back's ridge are not lit from below).
void setFurNormals(bool on);

// Normal mapping (plan wall-normal-maps) while set: the next lit draws take their normals from this GL texture, a
// tangent-space normal map on the bound texture's coordinates (u right, v up); 0 ends it. Ignored outside begin..end.
// A reach (plan building-normal-maps) fades the relief from `from` to nothing at `to` metres from the eye; the default
// has no end. A map with a reach holds x and y alone (TexFilter::Relief), an atlas whose pieces lie any way round: its
// ambient light never comes from one side.
struct NormalReach {
	float from = 0.f, to = 0.f;
	// Whether a thing whose nearest point is this far shows any relief: past it, draw without the map.
	[[nodiscard]] bool covers(float nearest) const { return to <= 0.f || nearest < to; }
};
void setNormalMap(unsigned texture, const NormalReach& reach = {});
// A decal's own relief (plan decal-normal-maps) while set: a tangent-space normal map on the bound texture's
// coordinates, blended over setNormalMap's (or alone without one); 0 ends it. Ignored outside begin..end.
void setOwnNormalMap(unsigned texture);
// A building's tiling detail from close by (plan building-detail-textures) while set, over its texture and its
// setNormalMap: rows its detail map's, edge the GL texture of its fieldstones' distance to their joints (0: none); a
// model with the detail's vertex attributes (AnimatedModel::SetDetail) alone. Null ends it.
void setDetail(const DetailMap* map, unsigned edge = 0);
// The light behind the next draws' window panes (plan night-lights), added to them alone; black ends it. Only for a
// model with the detail's vertex attributes, whose detail map marks the panes (no layer, u their share).
void setWindowGlow(float r, float g, float b);
constexpr unsigned DETAIL_ATTRIB = 8; // u, v, layer
constexpr unsigned DETAIL_ALONG_ATTRIB = 9; // the texture's coordinates' change along the detail's u, v
constexpr unsigned DETAIL_REACH_ATTRIB = 10; // the face's least and most u, v
// The normal map's coordinates over the plane the next quads lie in (plan decal-normal-maps: the wall behind a decal),
// along the plane's two axes a, b (a wall's x, y; a floor's or ceiling's x and depth): u = u0 + du a, v = v0 + dv b.
struct NormalPlane {
	float u0 = 0.f, du = 0.f, v0 = 0.f, dv = 0.f;
};
// While set, mapNormalQuad reads setNormalMap's map at the plane's coordinates; nullptr ends it (the map on the
// texture's coordinates again).
void setNormalPlane(const NormalPlane* plane);
// Before a quad from (x0, y0) to (x1, y1) on the plane's axes, textured from (s0, t0) to (s1, t1) (s along the first,
// t along the second): its normal map reads at the plane's coordinates there. Nothing without a plane.
void mapNormalQuad(float x0, float y0, float x1, float y1, float s0, float t0, float s1, float t1);

// Model frame blending (plan model-frame-interpolation): the vertex attributes a model draw puts its next key frame's
// positions and normals in.
// Beside DefaultShader's position 0, normal 1, colour 6 and texture coordinate 7.
constexpr unsigned NEXT_POSITION_ATTRIB = 2;
constexpr unsigned NEXT_NORMAL_ATTRIB = 3;
// While the scene is drawn with the shader: the next draws blend their vertices toward the next key frame's by t (0:
// none). False: no shader, a model draws one key frame.
bool setBlend(float t);

// Brightness multiplier around 1 for a fire with this seed at the current game time; 1 with the flicker off.
float flicker(uint32_t seed, float amount);
// Options > Graphics > Light flicker. On at start.
void setFlicker(bool on);

} // namespace Lighting

#endif
