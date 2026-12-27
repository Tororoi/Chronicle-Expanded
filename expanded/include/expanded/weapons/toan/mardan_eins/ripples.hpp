#pragma once

namespace dc::game {
struct BT_SHOT_EFFECT;
} // namespace dc::game

namespace expanded::mardan_eins {

// The ripples a summoned fish rises out of: the Brownboo turtle's bubbles and ripples (gedit/s09's kame_ex1) as one of
// Expanded's shot effects, burst at kRipplesScale of its size (times as much more for a fish over kRipplesFish long), its one clip (frames 1 to kRipplesClipEnd) played at
// kRipplesRate. It lies flat kRipplesLift over the highest floor under it (as far out as kRipplesReach, the widest ring;
// floor over kRipplesStep above its spot is a ledge, and left), so that no unevenness cuts it. The turtle's bubbles rise
// in clusters (awa*) from under its ripples up to them, wide of their middle; here each is moved up kBubbleLift and in
// to kBubbleSpread of its way from the clusters' middle (model units), so they rise into the air over the fish. It is
// the visual alone: it hits nothing. One plays at a time.
inline constexpr const char *kRipplesFile = "gedit/s09/chara/kame_ex1.chr";
inline constexpr float       kRipplesScale = 0.2f;
inline constexpr float       kRipplesClipEnd = 82.0f;
inline constexpr float       kRipplesRate = 0.75f; // the bubbles are gone by the time the fish swims off
inline constexpr float       kRipplesFish = 20.0f;
inline constexpr float       kRipplesReach = 75.0f * kRipplesScale;
inline constexpr float       kRipplesLift = 0.75f, kRipplesStep = 4.0f;
inline constexpr float       kBubbleLift = 66.0f, kBubbleSpread = 0.35f;
inline constexpr int         kRipplesShots = 1;

// The effect's description, for the weapon to register (shot_effects.hpp).
BT_SHOT_EFFECT *RipplesEffect();

// Ripples at spot (the ground there), times their size; one already playing is put out. False when the effect is not loaded on this floor.
bool RipplesStart(const float *spot, float times = 1.0f);
// One step (once a frame the monsters step unpaused): held at its spot, at its rate.
void RipplesStep();
// Put out now.
void RipplesEnd();
bool RipplesPlaying();
// The frame of its clip, or -1 when none plays.
float RipplesFrame();

} // namespace expanded::mardan_eins
