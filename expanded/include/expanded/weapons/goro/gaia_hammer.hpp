#pragma once

namespace dc::game {
class CSHOT_EFFECT;
struct BT_SHOT_EFFECT;
struct COLLISION_HIT;
} // namespace dc::game

namespace expanded {

// Gaia Hammer "Tremor": where Goro's charge attack lands, the burst a Golem's fists raise (dun/effect/g_wave1.chr: two
// rings of light running out along the floor around a stand of beams) in place of his impact's own model, and the
// shockwave reaches kTremorReach, not its native 15 (kSmashReach). His regular swing raises one too where it strikes
// the floor: one pulse, reaching kTremorSwingReach, of the swing's own damage. Each pulse of either strikes every
// monster it reaches, once (the game's own stops at the first it meets), throwing it away from where the hammer landed
// as the Baselard throws (kHeavyKickBack), and wears the hammer no further. The burst's rings run out to kTremorRing
// from its middle at its own size; it is drawn at the size that ends them at its shockwave's reach. The hammer's grown
// size (big_hammer.hpp) goes on both. Each landing shakes the camera more than its own does (TremorShake) and is felt
// as a light rumble. The burst is the visual alone. Super Steve's sphere
// lobs the smash's shockwave from Xiao's slingshot (xiao/gaia_shot.hpp).
inline constexpr float kTremorReach = 20.0f;
inline constexpr float kTremorSwingReach = 15.0f;
inline constexpr float kTremorRing = 17.2f;

// His charge attack's swings strike all through its motion; from kOverheadFrom, the top of the last, which comes down
// overhead to land at kUnderworldSmashLands (satans_ax.hpp), what the hammer strikes is thrown as its shockwave throws,
// away from where it is to land: kOverheadLands of the way out from him to its head as it strikes.
inline constexpr float kOverheadFrom = 478.0f;
inline constexpr float kOverheadLands = 0.75f;

// A camera shake as BtActStatus keeps it: how far up and down, what that loses each frame, and its frames.
struct TremorShake {
    float size;
    float decay;
    int   frames;
};

inline constexpr TremorShake kTremorSmashShake = {11.0f, 0.25f, 40}; // the game's: 8, 0.1, 30
inline constexpr TremorShake kTremorSwingShake = {4.0f, 0.15f, 25};  // the game's: 2, 0.01, 20

bool GaiaHammerWielded();

// The burst's description (registered for the Gaia Hammer and its sphere: shot_effects.hpp).
BT_SHOT_EFFECT *TremorEffect();

// Hooks (GoroKey_Play): his charge attack's impact set in slot of effect at at; then, the game's shake set, that
// landing felt; a hit of the charge attack's just set, the hammer's head at head; his swing of damage striking the
// floor at at, the game's shake set.
void GaiaImpact(CSHOT_EFFECT &effect, int slot, const float *at);
void GaiaSmashFelt();
void GaiaOverhead(const float *head, const float *goro, float time);
void GaiaSwing(const float *at, int damage);

// Hook: a shot effect planting its hit (ShotEffectHitSet, its reach settled): a pulse of his impact's spread to every
// monster it reaches.
void TremorPulse(const CSHOT_EFFECT &effect, int slot, COLLISION_HIT &hit);

// The smash's landing at at, whoever makes it: the burst, its shake and rumble, and one pulse of damage out to reach.
void TremorAt(const float *at, float reach, int damage);

// Whether a hit is a Tremor shockwave's, which wears no weapon HP (HitWearsWeapon).
bool TremorHit(const COLLISION_HIT &hit);

// A step; the floor changed (tests too).
void TremorStep();
void TremorReset();

} // namespace expanded
