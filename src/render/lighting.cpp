#include "lighting.h"
#include "detail.h"
#include "gl/shader.h"
#include "gl/skin.h"

#include "gl/gl_includes.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <bit>
#include <cstdint>
#include <string>
#include "../core/logger.h"
#include "../core/timer.h"
#include "../world/daylight.h"
#include "gl/matrix_stack.h"
#include "shadow_maps.h"
#include "sun_shadow.h"

namespace {
using Lighting::MAX_LIGHTS;
// The normal map's texture unit (plan wall-normal-maps), past the shadow maps' and the sun's, and a decal's own (plan
// decal-normal-maps).
constexpr int NORMAL_UNIT = ShadowMaps::SUN_UNIT + 1;
constexpr int OWN_NORMAL_UNIT = NORMAL_UNIT + 1;
// The detail pictures', their normals' and the fieldstone edges' (plan building-detail-textures).
constexpr int DETAIL_UNIT = OWN_NORMAL_UNIT + 1;
constexpr int DETAIL_NORMAL_UNIT = DETAIL_UNIT + 1;
constexpr int DETAIL_EDGE_UNIT = DETAIL_NORMAL_UNIT + 1;
constexpr std::array<float, 4> SAME_UV = {1.f, 1.f, 0.f, 0.f}; // uNormalUv: the normal map on the texture's coordinates

// The world shader (plan gl-core-world), GLSL 330 core: Batch's vertices (DefaultShader's attribute locations) or a
// model's vertex array, the matrices as uniforms.
// After the version line.
const char* const VERTEX_SRC = R"(
layout(location = 0) in vec4 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aNextPos; // Lighting::NEXT_POSITION_ATTRIB
layout(location = 3) in vec3 aNextNormal; // Lighting::NEXT_NORMAL_ATTRIB
layout(location = 6) in vec4 aColour;
layout(location = 7) in vec2 aUv;
uniform mat4 uMvp;
uniform mat4 uModelView;
uniform mat3 uNormalMatrix;
uniform vec4 uTint;
uniform float uBlend; // toward the next key frame of a model (plan model-frame-interpolation); 0: aPos as is
out vec3 vPos;
out vec3 vNormal;
out vec4 vColour;
out vec2 vUv;
#ifdef PANES
layout(location = 8) in vec3 aDetail; // Lighting::DETAIL_ATTRIB
out float vPane; // a window pane's share of the glow (plan night-lights)
#endif
#ifdef DETAIL
layout(location = 9) in vec4 aAlong; // Lighting::DETAIL_ALONG_ATTRIB
layout(location = 10) in vec4 aReach; // Lighting::DETAIL_REACH_ATTRIB
out vec3 vDetail;
out vec4 vAlong;
flat out vec4 vReach;
#endif
void main() {
#ifdef PANES
	vPane = aDetail.z < 0.5 ? aDetail.x : 0.0;
#endif
#ifdef DETAIL
	vDetail = aDetail;
	vAlong = aAlong;
	vReach = aReach;
#endif
	vec4 pos = aPos;
	vec3 normal = aNormal;
	if (uBlend > 0.0) {
		pos = vec4(mix(aPos.xyz, aNextPos, uBlend), 1.0);
		normal = normalize(mix(aNormal, aNextNormal, uBlend));
	}
	if (uSkinned > 0.5) { // plan skeletal-models: the bind pose moved by its joints
		mat4 skin = skinMatrix();
		pos = skin * pos;
		normal = mat3(skin) * normal;
	}
	vPos = vec3(uModelView * pos);
	vNormal = uNormalMatrix * normal;
	vColour = clamp(aColour * uTint, 0.0, 1.0); // as the fixed pipeline clamped glColor
	vUv = aUv;
	gl_Position = uMvp * pos;
}
)";

// After the version line.
const char* const FRAGMENT_SRC = R"(
const int MAX_LIGHTS = 16;
uniform sampler2D uTex;
uniform vec3 uAmbient;
uniform vec4 uFog; // colour, density per unit past uFogStart
uniform float uFogStart;
// The morning mist (plan morning-mist; mistAt in world/daylight.h): its density at the eye's height (0: none), one over
// the metres it thins by e in, the distance it starts at; its colour; the way up in eye space.
uniform vec3 uMist;
uniform vec3 uMistColour;
uniform vec3 uUp;
// The sun (plan outdoor-lighting): eye space, towards it; its colour, black indoors (no sun).
uniform vec3 uSunDir;
uniform vec3 uSunColour;
uniform float uEmissive;
// 1 = the texture's alpha is the metal mask (plan metallic-shading): 1 matte, 0 all metal; the draw's alpha is
// vColour's alone.
uniform float uMetalMask;
uniform float uFurNormals; // fur cards carry the skin's normals (plan animal-models): not turned to the eye
// 1 = uNormalTex is a tangent-space normal map (plan wall-normal-maps): u right, v up, read at vUv * uNormalUv.xy +
// uNormalUv.zw ((1, 1, 0, 0): uTex's coordinates; a decal: the wall's under it, plan decal-normal-maps).
uniform float uNormalMap;
// The map's relief fades from x to nothing at y metres from the eye (plan building-normal-maps); y 0: everywhere.
uniform vec2 uNormalReach;
uniform sampler2D uNormalTex;
uniform vec4 uNormalUv;
// 1 = uOwnNormalTex is a tangent-space normal map on uTex's coordinates (plan decal-normal-maps): a decal's own
// relief, over uNormalTex's.
uniform float uOwnNormal;
uniform sampler2D uOwnNormalTex;
uniform float uAlphaRef; // a fragment at or below it is dropped (glAlphaFunc(GL_GREATER)); -1: none
uniform float uOrtho; // 1 = an orthographic view (the inventory): the eye looks down -z at every fragment
// The edge zone (plan camera-zoom): past uEdgeFrame (window pixels: left, bottom, right, top) the draw dims by uEdgeDim,
// eased in over uEdgeFade pixels. uEdgeDim 0: none (no zone, or a monster's draw).
uniform vec4 uEdgeFrame;
uniform float uEdgeFade;
uniform float uEdgeDim;
uniform int uLightCount;
uniform vec4 uLightPos[MAX_LIGHTS]; // eye space xyz, radius in w
uniform vec3 uLightColor[MAX_LIGHTS];
// The lights with a shadow map (plan model-shadows): their index in uLightPos, how strongly the shadows show.
uniform int uShadowCount;
uniform int uShadowLight[MAX_SHADOWS];
uniform float uShadowStrength[MAX_SHADOWS];
SHADOW_SAMPLERS
// The sun's cascades (plan realistic-shadows): eye space to each one's map, the metres a texel covers, the view depth
// it ends at; how strongly they show. uSunCascades 0: none.
uniform sampler2DArrayShadow uSunShadow;
uniform int uSunCascades;
uniform mat4 uSunMap[SUN_CASCADES];
uniform float uSunTexel[SUN_CASCADES];
uniform float uSunEnd[SUN_CASCADES];
uniform float uSunStrength;
in vec3 vPos;
in vec3 vNormal;
in vec4 vColour;
in vec2 vUv;
out vec4 fragColour;
#ifdef PANES
in float vPane;
uniform vec3 uWindowGlow; // the light behind the panes (plan night-lights)
#endif
const float METAL_DIFFUSE = 0.7; // what is left of the diffuse light on full metal: it mostly reflects
const float METAL_SHININESS = 10.0; // Blinn-Phong exponent: broad, so small items catch it
const float METAL_SHINE = 2.2; // the highlight's strength, tinted by the metal's colour
const float SHADOW_BIAS = 0.05; // metres the receiver may sit behind the stored depth, against acne
const float SHADOW_NORMAL_OFFSET = 0.04; // metres the lookup starts off the surface along its normal
const float SHADOW_SOFT = 0.022; // the penumbra's sample spread, metres, grown with the distance
// The share of the light from a mapped light that reaches p: 4 taps round the direction (a tetrahedron's corners),
// the hardware's 2 x 2 compare each.
float softShadow(samplerCubeShadow map, vec3 d, float far) {
	float dist = length(d);
	float ref = (dist - SHADOW_BIAS) / far;
	float r = SHADOW_SOFT * (1.0 + dist * 0.32);
	float lit = texture(map, vec4(d + vec3(1.0, 1.0, 1.0) * r, ref));
	lit += texture(map, vec4(d + vec3(1.0, -1.0, -1.0) * r, ref));
	lit += texture(map, vec4(d + vec3(-1.0, 1.0, -1.0) * r, ref));
	lit += texture(map, vec4(d + vec3(-1.0, -1.0, 1.0) * r, ref));
	return lit * 0.25;
}
// 1: light i reaches p unhindered (no map, or nothing in the way).
float shadowOf(int i, vec3 p) {
	if (uShadowCount == 0)
		return 1.0;
	vec3 d = p - uLightPos[i].xyz;
	float far = uLightPos[i].w;
SHADOW_LOOKUPS	return 1.0;
}
const float SUN_NORMAL_OFFSET = 1.5; // texels the sun's lookup starts off the surface along its normal, against acne
const float SUN_SOFT = 0.75; // texels the 4 taps lie off the middle: with the hardware's 2 x 2, a soft edge
// The share of the sun reaching vPos (n: its surface's normal, eye space), by the first cascade it lies in; the last
// one's fades out over its last SUN_FADE metres.
float sunShadow(vec3 n) {
	float depth = -vPos.z;
	for (int c = 0; c < SUN_CASCADES; c++) {
		if (c >= uSunCascades)
			break;
		if (depth >= uSunEnd[c])
			continue;
		vec4 m = uSunMap[c] * vec4(vPos + n * (uSunTexel[c] * SUN_NORMAL_OFFSET), 1.0);
		float t = SUN_SOFT / float(SUN_MAP_SIZE);
		float lit = texture(uSunShadow, vec4(m.xy + vec2(-t, -t), float(c), m.z));
		lit += texture(uSunShadow, vec4(m.xy + vec2(t, -t), float(c), m.z));
		lit += texture(uSunShadow, vec4(m.xy + vec2(-t, t), float(c), m.z));
		lit += texture(uSunShadow, vec4(m.xy + vec2(t, t), float(c), m.z));
		lit *= 0.25;
		if (c == uSunCascades - 1)
			lit = mix(lit, 1.0, smoothstep(uSunEnd[c] - SUN_FADE, uSunEnd[c], depth));
		return mix(1.0, lit, uSunStrength);
	}
	return 1.0;
}
// The normal map's normal (plan wall-normal-maps) around n, the frame from the screen derivatives of position and
// texture coordinates (no tangent attribute; a mirrored texture flips with it). The derivatives are taken at the top
// of main, before a discard can stop a neighbour.
vec3 mappedNormal(vec3 n, vec3 m, vec3 dp1, vec3 dp2, vec2 duv1, vec2 duv2) {
	vec3 dp2perp = cross(dp2, n), dp1perp = cross(n, dp1);
	vec3 t = dp2perp * duv1.x + dp1perp * duv2.x;
	vec3 b = dp2perp * duv1.y + dp1perp * duv2.y;
	float scale = inversesqrt(max(max(dot(t, t), dot(b, b)), 1e-20));
	return normalize(mat3(t * scale, b * scale, n) * m);
}
// The ambient light's share on a normal-mapped surface: the relief lit from the upper left, as the textures had it
// baked in before (so the dark stays carved where no lamp reaches). m: the map's normal, its slopes NORMAL_SCALE times
// the baked ones (tools/textures/surfaces.py).
const float NORMAL_SCALE = 3.2;
const float FLAT_SLOPE = 0.03; // under four steps of an 8 bit map: a turn of less than 2 degrees
const vec3 AMBIENT_FROM = vec3(-0.42, 0.58, 0.70); // tangent space: up and to the left, out of the surface
// Under the sun the ambient is the sky's, from every side: the relief darkens the steep facets only, the same on every
// surface orientation (the tangent frame's "up and left" would differ per orientation outdoors; the sun term draws
// the relief's light side).
const vec3 SKY_FROM = vec3(0.0, 0.0, 1.0);
float ambientRelief(vec3 m) {
	// A map with a reach (a building's) holds its true slopes.
	vec2 slope = m.xy / max(m.z, 0.05) / (uNormalReach.y > 0.0 ? 1.0 : NORMAL_SCALE);
	vec3 l = normalize(dot(uSunColour, uSunColour) > 0.0 || uNormalReach.y > 0.0 ? SKY_FROM : AMBIENT_FROM);
	return clamp((dot(slope, l.xy) + l.z) / sqrt(dot(slope, slope) + 1.0) / l.z, 0.35, 1.35);
}
#ifdef DETAIL
uniform sampler2DArray uDetailTex; // red a factor on the wall's colour (half: 1), green the joint
uniform sampler2DArray uDetailNormal;
uniform sampler2D uDetailEdge; // a fieldstone's distance to its joint
uniform vec2 uDetailReach; // metres from the eye it is full to, gone from
uniform vec4 uDetailJoint[DETAIL_LAYERS]; // by layer: the joints' colour; w 1: a factor on the wall's
uniform vec2 uDetailMean[DETAIL_LAYERS]; // by layer: the baked picture's mean brightness, what keeps it (a factor)
in vec3 vDetail; // the picture's coordinates, the layer
in vec4 vAlong; // vUv's change along the picture's u (xy) and v (zw)
flat in vec4 vReach; // the least (xy) and the most (zw) of the picture's coordinates on this face
const float SPREAD = 12.0; // texels at most from here to a brick's middle
const vec3 BRIGHTNESS = vec3(0.3, 0.59, 0.11);
// The baked picture `texels` away from here, a brick's middle, a stone's inside; here where nothing is baked there.
vec3 bakedAt(vec2 texels, vec2 size, vec3 here) {
	vec3 there = textureLod(uTex, vUv + texels / size, 0.0).rgb * vColour.rgb;
	return mix(here, there, smoothstep(0.02, 0.08, dot(there, BRIGHTNESS)));
}
// The baked colour `to` away in the picture's coordinates, never past this face's edge (a texel inside it).
vec3 cellAt(vec2 to, vec2 size, vec3 here) {
	vec2 inset = 1.0 / max(vec2(length(vAlong.xy * size), length(vAlong.zw * size)), vec2(0.001));
	vec2 centre = (vReach.xy + vReach.zw) * 0.5;
	to = clamp(vDetail.xy + to, min(vReach.xy + inset, centre), max(vReach.zw - inset, centre)) - vDetail.xy;
	vec2 texels = (vAlong.xy * to.x + vAlong.zw * to.y) * size;
	return bakedAt(texels * min(1.0, SPREAD / max(length(texels), 0.001)), size, here);
}
// The surface from close by: colour (the baked one on entry) and the slopes of its relief, in the frame of the detail
// picture's u and v; baked: the baked normal map's x and y. The share of the detail is returned.
float detailed(int layer, float share, inout vec3 colour, vec2 baked, out vec2 slope) {
	int picture = DETAIL_PICTURE[layer];
	vec2 d = texture(uDetailTex, vec3(vDetail.xy, picture)).rg;
	vec2 dn = texture(uDetailNormal, vec3(vDetail.xy, picture)).xy * 2.0 - 1.0;
	dn *= DETAIL_STRENGTH[layer] / sqrt(max(1.0 - dot(dn, dn), 0.05));
	vec2 u = normalize(vAlong.xy), v = normalize(vAlong.zw);
	vec2 was = vec2(dot(baked, u), dot(baked, v)) / sqrt(max(1.0 - dot(baked, baked), 0.05));
	vec2 cells = DETAIL_CELLS[layer];
	float grain = mix(1.0, d.r * 2.0, DETAIL_STRENGTH[layer]);
	vec3 near;
	vec2 rise;
	vec2 size = vec2(textureSize(uTex, 0));
	if (cells.x > 0.0) { // the picture's bricks, each in the colour of its middle in the baked one
		vec2 q = vDetail.xy * cells;
		float shift = mod(floor(q.y), 2.0) < 0.5 ? DETAIL_SHIFT[layer] : 0.0;
		vec2 to = floor(vec2(q.x + shift, q.y)) + vec2(0.5 - shift, 0.5) - q;
		to = vec2(to.x / cells.x, cells.y > 0.0 ? to.y / cells.y : 0.0);
		vec3 cell = cellAt(to, size, colour);
		// Its middle baked nearly black behind a pillar or a frame: the brighter of its ends. One colour a brick.
		if (dot(cell, BRIGHTNESS) < 0.7 * uDetailMean[layer].x) {
			vec3 left = cellAt(to - vec2(0.32 / cells.x, 0.0), size, colour);
			vec3 right = cellAt(to + vec2(0.32 / cells.x, 0.0), size, colour);
			vec3 best = dot(left, BRIGHTNESS) > dot(right, BRIGHTNESS) ? left : right;
			cell = mix(best, cell, smoothstep(0.45, 0.62, dot(cell, BRIGHTNESS) / max(dot(best, BRIGHTNESS), 0.01)));
		}
		vec3 around = textureLod(uTex, vUv, 3.0).rgb * vColour.rgb;
		float lit = dot(around, BRIGHTNESS);
		if (layer != DETAIL_NET) // a sliver of a brick beside a frame has no bright end: not darker than what is around
			cell = max(cell, around * 0.72);
		vec4 j = uDetailJoint[layer];
		vec3 joint = j.w > 0.5 ? cell * j.rgb : j.rgb * clamp(lit / uDetailMean[layer].x, 0.3, 1.3);
		near = mix(cell, joint, d.g) * grain * uDetailMean[layer].y;
		rise = dn;
	} else if (layer == DETAIL_FIELDSTONE) { // the joint from the distance to it: sharp when stretched
		vec2 texel = 1.0 / size;
		vec4 at = vec4( // four taps half a texel off: smooth joints, no steps along the slanted ones
			texture(uDetailEdge, vUv + texel * vec2(-0.5, -0.5)).r, texture(uDetailEdge, vUv + texel * vec2(0.5, -0.5)).r,
			texture(uDetailEdge, vUv + texel * vec2(-0.5, 0.5)).r, texture(uDetailEdge, vUv + texel * vec2(0.5, 0.5)).r
		);
		float e = dot(at, vec4(0.25));
		vec2 g = vec2(at.y + at.w - at.x - at.z, at.z + at.w - at.x - at.y) * 0.5;
		vec2 away = g / max(dot(g, g), 2e-3); // texels a whole step of the distance takes
		vec2 inward = away * max(0.35 - e, 0.0);
		inward *= min(1.0, 6.0 / max(length(inward), 0.001)); // the bake's margin
		vec3 inside = max(bakedAt(inward, size, colour), colour);
		float width = max(fwidth(e), 0.015);
		float joint = 1.0 - smoothstep(0.15 - width, 0.15 + width, e);
		near = inside * mix(grain, 0.42 * mix(1.0, grain, 0.6), joint) * uDetailMean[layer].y;
		vec2 out2 = vec2(dot(g, u), dot(g, v)) / max(length(g), 1e-4); // towards the stone's middle
		rise = was * 0.3 + dn * (1.0 - 0.6 * joint) - out2 * 0.9 * smoothstep(0.08, 0.17, e) * (1.0 - smoothstep(0.17, 0.42, e));
	} else {
		near = colour * grain;
		rise = was + dn;
	}
	colour = mix(colour, near, share);
	slope = mix(was, rise, share);
	return share;
}
// mappedNormal for the detail's frame: its u and v each of their own length.
vec3 detailNormal(vec3 n, vec2 slope, vec3 dp1, vec3 dp2, vec2 d1, vec2 d2) {
	vec3 dp2perp = cross(dp2, n), dp1perp = cross(n, dp1);
	vec3 t = dp2perp * d1.x + dp1perp * d2.x;
	vec3 b = dp2perp * d1.y + dp1perp * d2.y;
	return normalize(n + normalize(t) * slope.x + normalize(b) * slope.y);
}
#endif
float mistShare(float away) {
	if (uMist.x <= 0.0)
		return 0.0;
	float rise = dot(uUp, vPos) * uMist.y;
	rise = abs(rise) < 0.01 ? 0.01 : rise;
	return 1.0 - exp(-uMist.x * (1.0 - exp(-rise)) / rise * max(away - uMist.z, 0.0));
}
float edgeLight() {
	if (uEdgeDim <= 0.0)
		return 1.0;
	vec2 p = gl_FragCoord.xy;
	vec2 past = max(uEdgeFrame.xy - p, p - uEdgeFrame.zw);
	return 1.0 - uEdgeDim * smoothstep(0.0, uEdgeFade, max(past.x, past.y));
}
void main() {
	vec3 dp1 = dFdx(vPos), dp2 = dFdy(vPos);
	vec2 duv1 = dFdx(vUv), duv2 = dFdy(vUv);
#ifdef DETAIL
	vec2 dd1 = dFdx(vDetail.xy), dd2 = dFdy(vDetail.xy);
#endif
	vec4 tex = texture(uTex, vUv);
	vec4 base = tex * vColour;
	float metal = 0.0;
	if (uMetalMask > 0.5) {
		metal = 1.0 - tex.a;
		base.a = vColour.a;
	}
	float away = length(vPos);
	float haze = 1.0 - exp(-uFog.w * max(away - uFogStart, 0.0));
#ifdef CUTOUT // a shader that may drop a fragment shades every hidden one too: the depth test comes after it
	if (base.a <= uAlphaRef)
		discard;
#endif
	if (uEmissive > 0.5) { // the fog by alpha: a premultiplied sprite's clear corners stay clear (sandstorm-halls)
		vec3 seen = mix(base.rgb * edgeLight(), uFog.rgb * base.a, haze);
		fragColour = vec4(mix(seen, uMistColour * base.a, mistShare(away)), base.a * lineCoverage());
		return;
	}
	vec3 n = normalize(vNormal);
	vec3 view = uOrtho > 0.5 ? vec3(0.0, 0.0, -1.0) : vPos; // from the eye to the fragment
	if (uFurNormals < 0.5 && dot(n, view) > 0.0) // two-sided: the winding in the old models and tiles is not consistent
		n = -n;
	vec3 surface = n; // before the normal map: the shadows' lookups start off the surface along it
	vec3 light = uAmbient;
	if (uNormalMap > 0.5 || uOwnNormal > 0.5) {
		vec3 m = uNormalMap > 0.5 ? texture(uNormalTex, vUv * uNormalUv.xy + uNormalUv.zw).xyz * 2.0 - 1.0
								  : vec3(0.0, 0.0, 1.0);
		if (uNormalReach.y > 0.0) {
			m.xy *= 1.0 - smoothstep(uNormalReach.x, uNormalReach.y, length(vPos));
			m.z = sqrt(max(1.0 - dot(m.xy, m.xy), 0.0));
		}
		if (uOwnNormal > 0.5) { // whiteout blend, in the frame of uNormalTex's coordinates (a mirrored decal flips)
			vec3 o = texture(uOwnNormalTex, vUv).xyz * 2.0 - 1.0;
			o.xy *= sign(uNormalUv.xy);
			m = normalize(vec3(m.xy + o.xy, m.z * o.z));
		}
#ifdef DETAIL
		int layer = int(vDetail.z + 0.5);
		float share = 1.0 - smoothstep(uDetailReach.x, uDetailReach.y, length(vPos));
		if (layer > 0 && share > 0.0) {
			vec2 slope;
			detailed(layer, share, base.rgb, m.xy, slope);
			light *= ambientRelief(normalize(vec3(slope, 1.0)));
			n = detailNormal(n, slope, dp1, dp2, dd1, dd2);
		} else
#endif
		// A building's map is flat over most of a face (plan building-normal-maps): no frame to work out there.
		if (uNormalReach.y <= 0.0 || dot(m.xy, m.xy) > FLAT_SLOPE * FLAT_SLOPE) {
			light *= ambientRelief(m);
			n = mappedNormal(n, m, dp1, dp2, duv1 * uNormalUv.xy, duv2 * uNormalUv.xy);
		}
	}
	vec3 eye = normalize(-view);
	vec3 shine = vec3(0.0);
	if (dot(uSunColour, uSunColour) > 0.0) { // no wrap: the side away from the sun gets the sky's light alone
		float sun = max(dot(n, uSunDir), 0.0);
		if (sun > 0.0 && uSunCascades > 0)
			sun *= sunShadow(surface);
		light += uSunColour * sun;
		if (metal > 0.0 && sun > 0.0)
			shine += uSunColour * pow(max(dot(n, normalize(uSunDir + eye)), 0.0), METAL_SHININESS);
	}
	for (int i = 0; i < MAX_LIGHTS; i++) {
		if (i >= uLightCount)
			break;
		vec3 d = uLightPos[i].xyz - vPos;
		float dist = length(d);
		vec3 l = d / max(dist, 0.001);
		float k = clamp(1.0 - dist / uLightPos[i].w, 0.0, 1.0);
		if (k <= 0.0)
			continue;
		float lambert = max(dot(n, l), 0.0) * 0.7 + 0.3; // wrapped, so grazing walls still glow
		float lit = k * k * shadowOf(i, vPos + surface * SHADOW_NORMAL_OFFSET);
		light += uLightColor[i] * (lit * lambert);
		if (metal > 0.0)
			shine += uLightColor[i] * (lit * pow(max(dot(n, normalize(l + eye)), 0.0), METAL_SHININESS));
	}
	light *= 1.0 - (1.0 - METAL_DIFFUSE) * metal;
	vec3 lit = base.rgb * (light + shine * (METAL_SHINE * metal)) * edgeLight();
#ifdef PANES
	lit += uWindowGlow * (vPane * edgeLight());
#endif
	fragColour = vec4(mix(mix(lit, uFog.rgb, haze), uMistColour, mistShare(away)), base.a * lineCoverage());
}
)";

struct Light {
	float x, y, z, radius;
	float r, g, b;
	float shadow; // LightDef::shadow
};

// The fragment shader with its shadow maps' samplers and lookups written out: GLSL 330 indexes no sampler array by a
// variable.
std::string fragmentSource() {
	std::string samplers, lookups;
	for (int s = 0; s < ShadowMaps::MAX_SHADOWS; s++) {
		const std::string n = std::to_string(s);
		samplers += "uniform samplerCubeShadow uShadow" + n + ";\n";
		lookups += "\tif (uShadowCount > " + n + " && uShadowLight[" + n +
				   "] == i)\n\t\treturn mix(1.0, softShadow(uShadow" + n + ", d, far), uShadowStrength[" + n + "]);\n";
	}
	std::string src = std::string("const int MAX_SHADOWS = ") + std::to_string(ShadowMaps::MAX_SHADOWS) + ";\n" +
					  "const int SUN_CASCADES = " + std::to_string(SunShadow::CASCADES) + ";\n" +
					  "const int SUN_MAP_SIZE = " + std::to_string(SunShadow::MAP_SIZE) + ";\n" +
					  "const float SUN_FADE = " + std::to_string(SunShadow::FADE) + ";\n" + Detail::GLSL + FRAGMENT_SRC;
	src.replace(src.find("SHADOW_SAMPLERS"), std::string("SHADOW_SAMPLERS").size(), samplers);
	src.replace(src.find("SHADOW_LOOKUPS"), std::string("SHADOW_LOOKUPS").size(), lookups);
	return src;
}

// What the vertex shader hands the fragment shader (a wide line's geometry shader passes them on).
constexpr WideLines::Varying VARYINGS[] = {{"vec3", "vPos"}, {"vec3", "vNormal"}, {"vec4", "vColour"}, {"vec2", "vUv"}};

// What a program's per-draw uniforms hold, so a draw sets only what changed: most draws in a row share the matrices
// and the toggles (each upload costs the software renderer a copy of its constants).
struct Uploaded {
	bool valid = false;
	Mat4 projection, modelView;
	std::array<float, 4> tint{};
	float emissive = 0.f, metalMask = 0.f, furNormals = 0.f, normalMap = 0.f, ownNormal = 0.f, blend = 0.f,
		  alphaRef = 0.f, edgeDim = 0.f;
	float skinned = 0.f;
	std::array<float, 4> normalUv{};
	std::array<float, 2> normalReach{};
	std::array<float, 3> windowGlow{};
};

// A build of the lighting program (one per WideLines::Stage) and its uniforms' locations.
struct Program {
	GLuint id = 0;
	GLint ambient = -1, fog = -1, fogStart = -1, mist = -1, mistColour = -1, up = -1, sunDir = -1, sunColour = -1,
		  emissive = -1, count = -1, pos = -1, colour = -1;
	GLint blend = -1, skinned = -1, metalMask = -1, furNormals = -1, normalMap = -1, normalUv = -1, normalReach = -1,
		  ownNormal = -1, ortho = -1, alphaRef = -1;
	GLint edgeFrame = -1, edgeFade = -1, edgeDim = -1;
	GLint shadowCount = -1, shadowLight = -1, shadowStrength = -1;
	GLint sunCascades = -1, sunMap = -1, sunTexel = -1, sunEnd = -1, sunStrength = -1;
	GLint mvp = -1, modelView = -1, normalMatrix = -1, tint = -1;
	WideLines::Uniforms lines;
	GLint windowGlow = -1;
	GLint detailReach = -1, detailJoint = -1, detailMean = -1;
	const DetailMap* detailHeld = nullptr; // whose rows it has, this frame
	bool fresh = false; // has the frame's atmosphere and lights (begin and commit clear it)
	Uploaded held;
};

// What the next draws are lit with: set by begin, commit and the toggles, uploaded to the program that draws.
struct State {
	float ortho = 0.f;
	float emissive = 0.f;
	float metalMask = 0.f;
	float furNormals = 0.f;
	float normalMap = 0.f; // setNormalMap
	float ownNormal = 0.f; // setOwnNormalMap
	std::array<float, 4> normalUv = SAME_UV; // mapNormalQuad
	std::array<float, 2> normalReach{}; // setNormalMap
	std::array<float, 3> windowGlow{}; // setWindowGlow
	const DetailMap* detail = nullptr; // setDetail
	const DetailMap* detailBound = nullptr; // whose pictures are on the units, this frame
	bool plane = false; // setNormalPlane
	Lighting::NormalPlane normalPlane;
	float blend = 0.f;
	bool edgeExempt = false; // setEdgeExempt
	std::array<float, 3> up{}; // the world's up in eye space, at begin
	std::array<float, 3> sunDir{}; // the atmosphere's, in eye space at begin
	int lightCount = 0;
	float pos[MAX_LIGHTS * 4] = {};
	float colour[MAX_LIGHTS * 3] = {};
	int shadowCount = 0; // the lights with a shadow map (plan model-shadows)
	std::array<int, ShadowMaps::MAX_SHADOWS> shadowLight{};
	std::array<float, ShadowMaps::MAX_SHADOWS> shadowStrength{};
	Mat4 eyeToWorld; // the camera's view inverted, at begin (plan realistic-shadows)
	ShadowMaps::SunMaps sun; // the sun's cascades
	WideLines::LineStyle outline; // setOutline
};

// Lighting::use: by WideLines::Stage, then the plain one again for the draws with an alpha reference (CUTOUT; plan
// building-normal-maps).
constexpr size_t CUTOUT_PROGRAM = WideLines::STAGES;
// Then the plain one with a building's detail (plan building-detail-textures).
constexpr size_t DETAIL_PROGRAM = CUTOUT_PROGRAM + 1;
// Then the plain one with lit window panes (plan night-lights); the one with the detail has them too.
constexpr size_t PANES_PROGRAM = DETAIL_PROGRAM + 1;
std::array<Program, PANES_PROGRAM + 1> gPrograms;
bool gFailed = false;
bool gActive = false;
Lighting::Atmosphere gAir;
Lighting::EdgeZone gEdge; // setEdgeZone, cleared by end
State gState;
Light gLights[64];
int gLightCount = 0;
bool gFlicker = true;

Program build(WideLines::Stage stage, const char* defines) {
	Program p;
	const char* const version = "#version 330 core\n";
	const std::string vertex = version + std::string(defines) + WideLines::vertexDefines(stage, VARYINGS) + Skin::GLSL +
							   VERTEX_SRC;
	const std::string fragment = version + std::string(WideLines::fragmentDefines(stage)) + defines +
								 WideLines::FRAGMENT_COVERAGE + fragmentSource();
	const std::string geometry = WideLines::geometrySource(stage, VARYINGS, version);
	p.id = linkProgram("Lighting", vertex.c_str(), fragment.c_str(), geometry.empty() ? nullptr : geometry.c_str());
	if (p.id == 0)
		return p;
	p.lines.find(p.id);
	auto at = [&p](const char* uniform) { return glGetUniformLocation(p.id, uniform); };
	p.ambient = at("uAmbient");
	p.fog = at("uFog");
	p.fogStart = at("uFogStart");
	p.mist = at("uMist");
	p.mistColour = at("uMistColour");
	p.up = at("uUp");
	p.sunDir = at("uSunDir");
	p.sunColour = at("uSunColour");
	p.emissive = at("uEmissive");
	p.count = at("uLightCount");
	p.pos = at("uLightPos");
	p.colour = at("uLightColor");
	p.blend = at("uBlend");
	p.skinned = at("uSkinned");
	p.metalMask = at("uMetalMask");
	p.furNormals = at("uFurNormals");
	p.normalMap = at("uNormalMap");
	p.normalUv = at("uNormalUv");
	p.normalReach = at("uNormalReach");
	p.ownNormal = at("uOwnNormal");
	p.ortho = at("uOrtho");
	p.alphaRef = at("uAlphaRef");
	p.edgeFrame = at("uEdgeFrame");
	p.edgeFade = at("uEdgeFade");
	p.edgeDim = at("uEdgeDim");
	p.windowGlow = at("uWindowGlow");
	p.detailReach = at("uDetailReach");
	p.detailJoint = at("uDetailJoint");
	p.detailMean = at("uDetailMean");
	p.mvp = at("uMvp");
	p.modelView = at("uModelView");
	p.normalMatrix = at("uNormalMatrix");
	p.tint = at("uTint");
	p.shadowCount = at("uShadowCount");
	p.shadowLight = at("uShadowLight");
	p.shadowStrength = at("uShadowStrength");
	p.sunCascades = at("uSunCascades");
	p.sunMap = at("uSunMap");
	p.sunTexel = at("uSunTexel");
	p.sunEnd = at("uSunEnd");
	p.sunStrength = at("uSunStrength");
	glUseProgram(p.id);
	glUniform1i(at("uTex"), 0);
	glUniform1i(at("uNormalTex"), NORMAL_UNIT);
	glUniform1i(at("uOwnNormalTex"), OWN_NORMAL_UNIT);
	glUniform1i(at("uDetailTex"), DETAIL_UNIT);
	glUniform1i(at("uDetailNormal"), DETAIL_NORMAL_UNIT);
	glUniform1i(at("uDetailEdge"), DETAIL_EDGE_UNIT);
	for (int s = 0; s < ShadowMaps::MAX_SHADOWS; s++)
		glUniform1i(at(("uShadow" + std::to_string(s)).c_str()), ShadowMaps::FIRST_UNIT + s);
	glUniform1i(at("uSunShadow"), ShadowMaps::SUN_UNIT);
	glUniform1f(p.alphaRef, -1.f);
	glUseProgram(0);
	return p;
}

// Lazy, so it runs with a current GL context. On failure the scene stays unlit (the default programs).
bool ensureProgram() {
	if (gPrograms[0].id != 0)
		return true;
	if (gFailed)
		return false;
	gFailed = true;
	for (size_t i = 0; i < gPrograms.size(); i++) {
		const bool plain = i == static_cast<size_t>(WideLines::Stage::None);
		if (i == DETAIL_PROGRAM)
			gPrograms[i] = build(WideLines::Stage::None, "#define DETAIL\n#define PANES\n");
		else if (i == PANES_PROGRAM)
			gPrograms[i] = build(WideLines::Stage::None, "#define PANES\n");
		else
			gPrograms[i] = build(
				i == CUTOUT_PROGRAM ? WideLines::Stage::None : static_cast<WideLines::Stage>(i),
				plain ? "" : "#define CUTOUT\n"
			);
		if (gPrograms[i].id == 0)
			return false;
	}
	gFailed = false;
	LOG_INFO("graphics", "Lighting shader ready");
	return true;
}

// The frame's atmosphere and lights into p (bound).
void uploadFrame(const Program& p) {
	glUniform3fv(p.ambient, 1, gAir.ambient);
	glUniform4f(p.fog, gAir.fog[0], gAir.fog[1], gAir.fog[2], gAir.fogDensity);
	glUniform1f(p.fogStart, gAir.fogStart);
	const float eye = gState.eyeToWorld.m[13] - gAir.mistFoot;
	glUniform3f(p.mist, gAir.mist * std::exp(-eye / MIST_FALL), 1.f / MIST_FALL, MIST_START);
	glUniform3fv(p.mistColour, 1, gAir.mistColour);
	glUniform3fv(p.up, 1, gState.up.data());
	glUniform3fv(p.sunDir, 1, gState.sunDir.data());
	glUniform3fv(p.sunColour, 1, gAir.sun);
	glUniform1f(p.ortho, gState.ortho);
	glUniform4f(p.edgeFrame, gEdge.left, gEdge.bottom, gEdge.right, gEdge.top);
	glUniform1f(p.edgeFade, std::max(gEdge.fade, 1.f));
	glUniform1i(p.count, gState.lightCount);
	if (gState.lightCount > 0) {
		glUniform4fv(p.pos, gState.lightCount, gState.pos);
		glUniform3fv(p.colour, gState.lightCount, gState.colour);
	}
	glUniform1i(p.shadowCount, gState.shadowCount);
	if (gState.shadowCount > 0) {
		glUniform1iv(p.shadowLight, gState.shadowCount, gState.shadowLight.data());
		glUniform1fv(p.shadowStrength, gState.shadowCount, gState.shadowStrength.data());
	}
	const ShadowMaps::SunMaps& sun = gState.sun;
	glUniform1i(p.sunCascades, sun.cascades);
	if (sun.cascades > 0) {
		std::array<float, size_t{16} * SunShadow::CASCADES> maps{};
		for (size_t c = 0; c < SunShadow::CASCADES; c++)
			std::ranges::copy(sun.eyeToMap[c].m, maps.begin() + static_cast<std::ptrdiff_t>(c * 16));
		glUniformMatrix4fv(p.sunMap, sun.cascades, GL_FALSE, maps.data());
		glUniform1fv(p.sunTexel, sun.cascades, sun.texel.data());
		glUniform1fv(p.sunEnd, sun.cascades, sun.ends.data());
		glUniform1f(p.sunStrength, sun.strength);
	}
}

// One uniform float into the bound program, unless it holds it already.
void setFloat(bool valid, GLint location, float& held, float value) {
	if (valid && held == value)
		return;
	held = value;
	glUniform1f(location, value);
}

// The inverse transpose of m's upper 3 x 3 (gl_NormalMatrix), column-major.
std::array<float, 9> normalMatrix(const Mat4& m) {
	const float a = m.at(0, 0), b = m.at(0, 1), c = m.at(0, 2);
	const float d = m.at(1, 0), e = m.at(1, 1), f = m.at(1, 2);
	const float g = m.at(2, 0), h = m.at(2, 1), k = m.at(2, 2);
	const float c00 = e * k - f * h, c01 = f * g - d * k, c02 = d * h - e * g;
	const float det = a * c00 + b * c01 + c * c02;
	const float s = det != 0.f ? 1.f / det : 0.f;
	// (M^-1)^T = the cofactors over det; column-major, element (row r, column c) at [c * 3 + r].
	return {
		c00 * s,
		(c * h - b * k) * s,
		(b * f - c * e) * s,
		c01 * s,
		(a * k - c * g) * s,
		(c * d - a * f) * s,
		c02 * s,
		(b * g - a * h) * s,
		(a * e - b * d) * s
	};
}
} // namespace

void Lighting::begin() {
	gLightCount = 0;
	gActive = ensureProgram();
	if (!gActive)
		return;
	gState = {};
	gState.ortho = gProj.top().m[11] == 0.f ? 1.f : 0.f; // a perspective divides by -z: -1 there
	gState.eyeToWorld = SunShadow::rigidInverse(gMv.top());
	const Vec4 up = gMv.top() * Vec4{0.f, 1.f, 0.f, 0.f};
	gState.up = {up.x, up.y, up.z};
	const Vec4 sun = gMv.top() * Vec4{gAir.sunDir[0], gAir.sunDir[1], gAir.sunDir[2], 0.f};
	const float length = std::sqrt(sun.x * sun.x + sun.y * sun.y + sun.z * sun.z);
	if (length > 0.f)
		gState.sunDir = {sun.x / length, sun.y / length, sun.z / length};
	gState.detailBound = nullptr;
	for (Program& p : gPrograms)
		p.fresh = false;
}

void Lighting::add(float x, float y, float z, const LightDef& def, uint32_t seed) {
	if (!gActive || gLightCount >= static_cast<int>(sizeof(gLights) / sizeof(gLights[0])))
		return;
	const Vec4 eye = gMv.top() * Vec4{x, y, z, 1.f};
	float k = flicker(seed, def.flicker);
	gLights[gLightCount++] =
		{eye.x, eye.y, eye.z, def.radius * (0.95f + 0.05f * k), def.r * k, def.g * k, def.b * k, def.shadow};
}

// Over MAX_LIGHTS, the ones nearest to the first light added (the player's) win.
void Lighting::commit() {
	if (!gActive)
		return;
	if (gLightCount > MAX_LIGHTS) {
		Light focus = gLights[0];
		auto dist2 = [&](const Light& l) {
			return (l.x - focus.x) * (l.x - focus.x) + (l.y - focus.y) * (l.y - focus.y) +
				   (l.z - focus.z) * (l.z - focus.z);
		};
		std::partial_sort(gLights, gLights + MAX_LIGHTS, gLights + gLightCount, [&](const Light& a, const Light& b) {
			return dist2(a) < dist2(b);
		});
		gLightCount = MAX_LIGHTS;
	}
	float* p = gState.pos;
	float* c = gState.colour;
	for (int i = 0; i < gLightCount; i++) {
		const Light& l = gLights[i];
		*p++ = l.x;
		*p++ = l.y;
		*p++ = l.z;
		*p++ = l.radius;
		*c++ = l.r;
		*c++ = l.g;
		*c++ = l.b;
	}
	gState.lightCount = gLightCount;
	// The sun's shadows (plan realistic-shadows), from the casters captured; outdoors, in a perspective view.
	const bool sunny = gAir.sun[0] + gAir.sun[1] + gAir.sun[2] > 0.f && gState.ortho < 0.5f;
	if (sunny) {
		const Mat4& p = gProj.top();
		const float near = p.m[14] / (p.m[10] - 1.f);
		gState.sun = ShadowMaps::renderSun(
			{gAir.sunDir[0], gAir.sunDir[1], gAir.sunDir[2]},
			gState.eyeToWorld,
			1.f / p.m[0],
			1.f / p.m[5],
			near
		);
	} else
		gState.sun = {};
	// The models' shadows (plan model-shadows): the maps of the nearest casting lights, from the models captured.
	std::array<float, MAX_LIGHTS> casts{};
	for (int i = 0; i < gLightCount; i++)
		casts[static_cast<size_t>(i)] = gLights[i].shadow;
	std::array<ShadowMaps::Slot, ShadowMaps::MAX_SHADOWS> slots{};
	gState.shadowCount = gState.ortho > 0.5f ? 0
											 : ShadowMaps::render(gState.pos, casts.data(), gLightCount, slots.data());
	for (int s = 0; s < gState.shadowCount; s++) {
		gState.shadowLight[static_cast<size_t>(s)] = slots[static_cast<size_t>(s)].light;
		gState.shadowStrength[static_cast<size_t>(s)] = slots[static_cast<size_t>(s)].strength;
	}
	for (Program& p : gPrograms)
		p.fresh = false;
}

void Lighting::setAtmosphere(const Atmosphere& air) { gAir = air; }

void Lighting::setEdgeZone(const EdgeZone& zone) { gEdge = zone; }

void Lighting::setEdgeExempt(bool on) { gState.edgeExempt = on; }

void Lighting::end() {
	gActive = false;
	gEdge = {}; // the next scene (the inventory's models) has none unless it sets one
}

bool Lighting::active() { return gActive; }

Batch& Lighting::batch() {
	static Batch world;
	world.program = use;
	return world;
}

bool Lighting::use(const DefaultShader::Style& style, const Mat4& projection, const Mat4& modelView) {
	if (!gActive)
		return DefaultShader::use(style, projection, modelView); // unlit: texture times colour
	const WideLines::LineStyle& line = gState.outline.backEdges ? gState.outline : style.line;
	const WideLines::Stage stage = WideLines::stageOf(line);
	const bool cutout = stage == WideLines::Stage::None && style.kind == DefaultShader::Kind::AlphaTest;
	const bool detail = stage == WideLines::Stage::None && !cutout && gState.detail != nullptr;
	const bool panes = stage == WideLines::Stage::None && !cutout && gState.windowGlow != std::array<float, 3>{};
	Program& core = gPrograms
		[cutout	  ? CUTOUT_PROGRAM
		 : detail ? DETAIL_PROGRAM
		 : panes  ? PANES_PROGRAM
				  : static_cast<size_t>(stage)];
	glUseProgram(core.id);
	if (!core.fresh) {
		uploadFrame(core);
		core.fresh = true;
		core.detailHeld = nullptr;
	}
	if (stage != WideLines::Stage::None)
		core.lines.set(line);
	if (detail && core.detailHeld != gState.detail) {
		core.detailHeld = gState.detail;
		std::array<float, std::size_t{4} * DetailMap::LAYERS> joints{};
		std::array<float, std::size_t{2} * DetailMap::LAYERS> means{};
		for (size_t i = 0; i < gState.detail->rows.size(); i++) {
			std::ranges::copy(gState.detail->rows[i].joint, joints.begin() + static_cast<std::ptrdiff_t>(4 * i));
			means[2 * i] = gState.detail->rows[i].mean;
			means[2 * i + 1] = gState.detail->rows[i].gain;
		}
		glUniform4fv(core.detailJoint, DetailMap::LAYERS, joints.data());
		glUniform2fv(core.detailMean, DetailMap::LAYERS, means.data());
		glUniform2f(core.detailReach, Detail::FULL, Detail::GONE);
	}
	Uploaded& held = core.held;
	setFloat(held.valid, core.emissive, held.emissive, gState.emissive);
	setFloat(held.valid, core.metalMask, held.metalMask, gState.metalMask);
	setFloat(held.valid, core.furNormals, held.furNormals, gState.furNormals);
	setFloat(held.valid, core.normalMap, held.normalMap, gState.normalMap);
	setFloat(held.valid, core.ownNormal, held.ownNormal, gState.ownNormal);
	if (!held.valid || held.normalUv != gState.normalUv) {
		held.normalUv = gState.normalUv;
		glUniform4fv(core.normalUv, 1, held.normalUv.data());
	}
	if (!held.valid || held.normalReach != gState.normalReach) {
		held.normalReach = gState.normalReach;
		glUniform2fv(core.normalReach, 1, held.normalReach.data());
	}
	if ((detail || panes) && (!held.valid || held.windowGlow != gState.windowGlow)) {
		held.windowGlow = gState.windowGlow;
		glUniform3fv(core.windowGlow, 1, held.windowGlow.data());
	}
	setFloat(held.valid, core.blend, held.blend, gState.blend);
	setFloat(held.valid, core.skinned, held.skinned, Skin::on());
	setFloat(held.valid, core.edgeDim, held.edgeDim, gState.edgeExempt ? 0.f : gEdge.dim);
	setFloat(
		held.valid,
		core.alphaRef,
		held.alphaRef,
		style.kind == DefaultShader::Kind::AlphaTest ? style.alphaRef : -1.f
	);
	const std::array<float, 4> tint{style.tint[0], style.tint[1], style.tint[2], style.tint[3]};
	if (!held.valid || tint != held.tint) {
		held.tint = tint;
		glUniform4fv(core.tint, 1, tint.data());
	}
	// Bit for bit: a -0 is another matrix to the rasteriser's rounding.
	auto same = [](const Mat4& a, const Mat4& b) {
		for (size_t i = 0; i < 16; i++)
			if (std::bit_cast<std::uint32_t>(a.m[i]) != std::bit_cast<std::uint32_t>(b.m[i]))
				return false;
		return true;
	};
	if (!held.valid || !same(projection, held.projection) || !same(modelView, held.modelView)) {
		held.projection = projection;
		held.modelView = modelView;
		const Mat4 mvp = projection * modelView;
		glUniformMatrix4fv(core.mvp, 1, GL_FALSE, mvp.data());
		glUniformMatrix4fv(core.modelView, 1, GL_FALSE, modelView.data());
		glUniformMatrix3fv(core.normalMatrix, 1, GL_FALSE, normalMatrix(modelView).data());
	}
	held.valid = true;
	return true;
}

void Lighting::setEmissive(bool on) { gState.emissive = on ? 1.f : 0.f; }

void Lighting::setOutline(const WideLines::LineStyle& line) { gState.outline = line; }

DefaultShader::Fog Lighting::emissiveFog() {
	if (!gActive)
		return {};
	return {gAir.fog[0], gAir.fog[1], gAir.fog[2], gAir.fogDensity, gAir.fogStart};
}

void Lighting::setMetalMask(bool on) { gState.metalMask = on ? 1.f : 0.f; }
void Lighting::setFurNormals(bool on) { gState.furNormals = on ? 1.f : 0.f; }

void Lighting::setNormalMap(unsigned texture, const NormalReach& reach) {
	const float on = texture != 0 && gActive ? 1.f : 0.f;
	gState.normalReach = on != 0.f ? std::array<float, 2>{reach.from, reach.to} : std::array<float, 2>{};
	if (on == 0.f && gState.normalMap == 0.f)
		return;
	gState.normalMap = on;
	if (on == 0.f)
		return;
	glActiveTexture(GL_TEXTURE0 + NORMAL_UNIT);
	glBindTexture(GL_TEXTURE_2D, texture);
	glActiveTexture(GL_TEXTURE0);
}

void Lighting::setWindowGlow(float r, float g, float b) { gState.windowGlow = {r, g, b}; }

void Lighting::setDetail(const DetailMap* map, unsigned edge) {
	gState.detail = gActive && map != nullptr && Detail::load() ? map : nullptr;
	if (gState.detail == nullptr || gState.detail == gState.detailBound)
		return;
	gState.detailBound = map;
	Detail::bind(DETAIL_UNIT, DETAIL_NORMAL_UNIT);
	glActiveTexture(GL_TEXTURE0 + DETAIL_EDGE_UNIT);
	glBindTexture(GL_TEXTURE_2D, edge);
	glActiveTexture(GL_TEXTURE0);
}

void Lighting::setOwnNormalMap(unsigned texture) {
	const float on = texture != 0 && gActive ? 1.f : 0.f;
	if (on == 0.f && gState.ownNormal == 0.f)
		return;
	gState.ownNormal = on;
	if (on == 0.f)
		return;
	glActiveTexture(GL_TEXTURE0 + OWN_NORMAL_UNIT);
	glBindTexture(GL_TEXTURE_2D, texture);
	glActiveTexture(GL_TEXTURE0);
}

void Lighting::setNormalPlane(const NormalPlane* plane) {
	gState.plane = plane != nullptr;
	if (plane != nullptr)
		gState.normalPlane = *plane;
	gState.normalUv = SAME_UV;
}

void Lighting::mapNormalQuad(float x0, float y0, float x1, float y1, float s0, float t0, float s1, float t1) {
	if (!gState.plane || s0 == s1 || t0 == t1)
		return;
	const NormalPlane& p = gState.normalPlane;
	// u = p.u0 + p.du * x at both ends: u = a * s + b over the quad's texture coordinates; v the same over y.
	const float a = p.du * (x1 - x0) / (s1 - s0);
	const float c = p.dv * (y1 - y0) / (t1 - t0);
	gState.normalUv = {a, c, p.u0 + p.du * x0 - a * s0, p.v0 + p.dv * y0 - c * t0};
}

bool Lighting::setBlend(float t) {
	if (!gActive)
		return false;
	gState.blend = t;
	return true;
}

void Lighting::setFlicker(bool on) { gFlicker = on; }

float Lighting::flicker(uint32_t seed, float amount) {
	if (amount <= 0.f || !gFlicker)
		return 1.f;
	float t = static_cast<float>(GameClock::now()) / 1000.f;
	float s = static_cast<float>(seed % 997U);
	float wave = 0.55f * std::sin(t * 7.3f + s) + 0.3f * std::sin(t * 13.9f + s * 1.7f) +
				 0.15f * std::sin(t * 29.1f + s * 2.3f);
	return 1.f + 0.18f * amount * wave;
}
