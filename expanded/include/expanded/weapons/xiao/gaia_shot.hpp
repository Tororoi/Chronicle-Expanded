#pragma once

namespace dc::game {
class CSHOT;
struct BT_SHOT_EFFECT;
} // namespace dc::game

namespace expanded {

// Super Steve carrying the Gaia Hammer's SynthSphere: Tremor from Xiao's slingshot. A shot held drawn kGaiaShotFrames
// flies as the ball an Earth Digger spits (dun/effect/magic_isi.chr): let go along her aim at a pellet's speed, it falls
// kGaiaShotFall more a step, so a level one comes down some 90 units out.
// Where it meets the floor or a monster, the smash's own shockwave goes off (TremorAt), which is all its damage: it
// plants no hit itself. Against a wall it only bursts, as the Earth Digger's does. Times are game frames.
inline constexpr int   kGaiaShotFrames = 60;
inline constexpr float kGaiaShotFall = 0.08f; // the Spirit Beast cat's (divine_beast_title.hpp): it lands as far out
inline constexpr int   kGaiaShotLife = 300;
// A monster struck no higher than this off the floor sends the shockwave along the floor under it, else from where the
// ball met it.
inline constexpr float kGaiaShotDrop = 20.0f;

// The ball's description (registered for the sphere: shot_effects.hpp).
BT_SHOT_EFFECT *GaiaBallEffect();

bool GaiaShotActive();

// Hooks: one step (once a frame the monsters step unpaused); Xiao fired a pellet into slot of shots; a pellet about to
// step; one ended at point, struck when on a monster.
void GaiaShotStep();
void GaiaShotFired(CSHOT &shots, int slot);
void GaiaShotFlying(CSHOT &shots, int slot);
void GaiaShotEnded(const CSHOT &shots, int slot, const float *point, bool struck);

// Whether slot of shots is a ball, whose shockwave is its hit (PelletHurts).
bool GaiaShotBall(const CSHOT &shots, int slot);

// The floor changed (tests too).
void GaiaShotReset();

} // namespace expanded
