#pragma once

#include <array>
#include <cstdint>
#include <span>

#include "shot_utils.hpp"

namespace dc::game {
class CCharacter;
class CSHOT_EFFECT;
struct SV_FISH_DATA;
} // namespace dc::game

namespace expanded {

// The Mardan swords' summon: with a Mardan Eins, a Mardan Twei or an Arise Mardan in Toan's hand, or its SynthSphere
// on Xiao's Super Steve (the same in every way, by Super Steve's attack and stats), holding the guard pose
// kSummonGuardFrames (the clock runs from the first frame in the pose while R1 stays down; a cyan builds on the
// caller over its last kSummonRampFrames, and the game's charge-complete flash comes at the summon) calls up a fish.
// It rises out of ripples (mardan_eins/ripples.hpp) on the ground at the midpoint between the caller and the monster
// locked on to, or kSummonAhead ahead, whichever is nearer, on the floor there (the caller's own with none found).
//
// The fish is one of the kinds the records list holds (fish_records.hpp), picked at random, at the size of its best
// catch, drawn as the caught fish is (its angling model at that size) with kFishTint added to its light and a glow
// disc behind it in its kind's colour (FishGlow), as wide as it is long. It swims as its kind does
// (data/fish_swims.hpp, a pack of its own: the angling's keeps its motions): hovering while it rises, cruising round
// the caller, chasing a monster. From kFishRiseStart frames into the ripples it rises over kFishRiseFrames out of
// the ground to its hover over the floor (FishHover), then swims at kFishSwimSpeed for the living monster nearest it
// within kFishSeekReach, turning kFishTurnDegrees a frame (homing.hpp, as the Crystal Ring's arrows do); with none
// it circles the caller kFishCircleRadius out, at its hover. Reaching a monster's body (within kFishReach times its
// length of a hurt sphere), it strikes it once, a hit of the weapon's (its abilities, anti-monster stats and
// selected element) at the weapon's attack times the fish's multiplier (FishSummonMultiplier), and goes: faded over
// kFishFadeFrames, its disc shrunk away over kDiscShrinkFrames. Unspent after kFishLifeFrames, or met by a monster's
// shot (FishSummonShot), it goes the same way. A Mardan Eins has one fish up at a time (its disc included), a Mardan
// Twei two and an Arise Mardan three (FishSummonLimit), each on its own clock; the guard is let go between one and
// the next. They go when the caller or the sword (or its sphere) is put away, and with the floor. Times are game
// frames.
inline constexpr int   kMostFish = 3;
inline constexpr int   kSummonGuardFrames = 60;
inline constexpr int   kSummonRampFrames = 30;
inline constexpr float kSummonAhead = 25.0f;
inline constexpr float kFishTint = 50.0f;
inline constexpr int   kFishRiseStart = 20, kFishRiseFrames = 60;
inline constexpr float kFishHover = 6.0f;
// A big fish keeps higher, as low as it can: its body at its lowest just kFishClearance over the floor.
inline constexpr float kFishClearance = 0.5f;
inline constexpr float kFishSwimSpeed = 0.4f;
inline constexpr float kFishTurnDegrees = 1.5f;
inline constexpr float kFishSeekReach = 150.0f;
inline constexpr float kFishCircleRadius = 30.0f;
inline constexpr float kFishReach = 0.25f;
inline constexpr int   kFishLifeFrames = 1200;
inline constexpr int   kFishFadeFrames = 15, kDiscShrinkFrames = 30;

// The multiplier on the weapon's attack: the fishing points a fish of the kind at size is worth (FishPoints), one time
// for every kFishPointsPerTime of them; kRareFishPointsPerTime for an Umadakara or a Mardan or Baron Garayan.
inline constexpr float kFishPointsPerTime = 14.0f;
inline constexpr float kRareFishPointsPerTime = 28.0f;

float FishSummonMultiplier(int fish_kind, float size);

// How fast a kind swims, times kFishSwimSpeed: a Kaiji 2, a Hamahama, a Heela, an Umadakara or an Opah 1.5,
// a Bon, a Piccoly, a Tarton or a Pupfish 0.5, a Moon Ray 0.75, a Manbo 0.1, the rest 1. It turns as much faster or slower, so every kind's turning
// circle is the same.
float FishSwimPace(int fish_kind);

// Whether a kind drifts: lying on its side, hovering all the while (the Manbo, as sunfish bask).
bool FishDrifts(int fish_kind);

// The rotation (CObject's, about x, then y, then z) of a fish heading along heading (unit), rolled over its own length.
void FishRotation(const float *heading, float roll, float *rotation);

// The size of a kind's best catch in records (a record's rank is its size in tenths), or 0 with none.
float BestCatchSize(std::span<const SV_FISH_DATA> records, int fish_kind);

// Where the fish is called up across the ground (x, z) for a caller at player facing yaw, and the monster locked on to
// at target (null for none).
void SummonSpot(const float *player, float yaw, const float *target, float *spot);

// The middle of a fish's body as it is seen (its silhouette's), for the glow disc: above at, square to the way it swims
// (heading, a unit vector), as far as the kind's body stands above its mouth at size.
void FishBodyMiddle(int fish_kind, float size, const float *at, const float *heading, float *middle);

// How high over the floor a fish's mouth keeps as it swims, for its body to clear the floor; and how high it rises and
// circles: that, or kFishHover if more.
float FishLeastHeight(int fish_kind, float size);
float FishHover(int fish_kind, float size);

// Each kind's glow: the colour most of its texture is (its commonest shade, at full brightness).
std::array<std::uint8_t, 3> FishGlow(int fish_kind);

// The fish a sword (its item number) has up at most: 0 for one that calls none.
int FishSummonLimit(int item_no);

// The phase a summon is in, for the tests.
enum class FishSummonPhase {
    kIdle,
    kRising,   // out of the ripples
    kSwimming, // hovering, after a monster or round the caller
    kGoing,    // struck or spent: fading, its disc shrinking
};

// How many are up, and the phase of the one in a place (0 on: a fish takes the first free as it is called).
int             FishSummonCount();
FishSummonPhase FishSummonState(int place = 0);
// The fish's kind (-1 with none), its motion (a FishSwim, -1 with none), size, where it is (its middle) and which way it
// swims (a unit vector).
int   SummonedFishKind(int place = 0);
int   SummonedFishSwim(int place = 0);
float SummonedFishSize(int place = 0);
void  SummonedFishAt(float *at, int place = 0);
void  SummonedFishHeading(float *heading, int place = 0);

// Hooks: a step (once a frame the monsters step unpaused); the draw, after the monsters; the light it adds to a
// character's draw (the caller's charge, a fish's tint).
void FishSummonStep();
void FishSummonDraw();
void FishSummonLight(const CCharacter &character, float *ambient);
// Hook: a shot effect's collision test (CSHOT_EFFECT::Step), result as answered so far. A monster's shot in flight that
// meets a fish's body (out of the ground, and not going already) stops as at a wall, and the fish goes; the player's
// shots pass through.
SHOT_COLLISION_RESULT FishSummonShot(const CSHOT_EFFECT &effect, int slot, SHOT_COLLISION_RESULT result, float *hit_position,
                                     const float *position);

// Taken down (the floor changed), for tests too.
void FishSummonReset();

// Tests stand in for the controller (whether R1 is held; nullptr: the controller's) and the roll of the kind (an index
// into the kinds caught, of count; nullptr: ModRoll's).
using SummonButtonHeld = bool (*)();
void SetFishSummonGuardButton(SummonButtonHeld held);
using SummonKindRoll = int (*)(int count);
void SetFishSummonKindRoll(SummonKindRoll roll);

} // namespace expanded
