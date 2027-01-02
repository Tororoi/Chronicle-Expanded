#pragma once

#include <span>

#include "expanded/data/town_scene.hpp"

namespace dc::game {
class CCPoly;
class CCameraFollow;
class CCharacter;
struct FishInfo;
} // namespace dc::game

namespace expanded {

struct FloorDropZone;

// The game's fishing hooks, each calling the features that act there in turn.

// FishingLoadFish's spots Expanded names.
inline constexpr int kPeanutPond = 1;
inline constexpr int kMatatakiWaterfall = 2;
inline constexpr int kEastHarbor = 3;
inline constexpr int kMuskaLackaOasis = 4;
inline constexpr int kBrownbooSpot = 5, kYellowDropsSpot = 7, kDarkShrineSpot = 9;

// The bait Expanded names: its index in esa_info (CFish's food_kind).
inline constexpr int kMellowBanana = 7;

// The kind of fish FishingLoadFish loads in a spot's slot: kind, the game's roll (-1 for none), as the weapons change it;
// rare_interval is the slot's one-in-n chance of a Garayan for the time of day.
int FishKind(int kind, int rare_interval);

// A fish's size as CFish::SetScale makes it: size, the game's roll for a kind of info, as the weapons change it.
float FishSize(float size, const FishInfo &info);

// FishingLoadFish having loaded a spot's fish (spot, the script's fish set), and FishingStepFish about to step them.
void FishSpotLoaded(int spot);
// The spot fished last (FishSpotLoaded's), -1 before any.
int  FishingSpotNow();
void FishStep();

// The fish held up at Brownboo and Yellow Drops glow, and at Yellow Drops the dark shapes in the water too: added to each
// one's ambient (0-255 units, red, green and blue alike) as it is drawn (CharacterLight).
inline constexpr float kBrownbooGlow = 40.0f, kYellowDropsGlow = 40.0f;

void FishSpotLight(const dc::game::CCharacter &character, float *ambient);

// The distance from which fish notice the bait on the hook (FishingStepFish): radius, the game's for bait item_no, as
// the weapons' passives change it.
float BaitNoticeRadius(int item_no, float radius);

// A fish's affinity for bait (esa_type), as CFish's rolls to notice, nibble and bite it and the Mardan swords' steering
// read it: info's food_affinity, or for one of Expanded's baits (town/baits.hpp) the bait's for the fish's kind, as the
// weapons' passives change it.
float BaitAffinity(const FishInfo &info, int bait);

// The kind of a fish FishingLoadFish puts in spot, the game's drawn kind, at the time of day (EdGetTime's): the Matataki
// waterfall's Gummy is a Niler and East Harbor's Piccoly a Gobbler. The oasis's normal fish are drawn anew: in every
// hundred, 30 Gobblers, 10 Pupfish (AddedFishKind) and 30 Dens and Heelas each, but 40 Dens to 20 Heelas at night and the
// other way round in the afternoon. It has no Negies, which are Yellow Drops' alone.
int PoolFish(int spot, int kind, int time);

// The info LoadFish copies from fish_info for a fish of kind: a Piccoly likes only the Mellow Banana, fully.
void FishInfoLoaded(FishInfo &info, int kind);

// FishingLoadFish at Expanded's spots (expanded/data/fishing_spots.hpp): the kind of a fish from the slot's roll and
// rare_interval, kind elsewhere; the fish count (elsewhere count, and one more but at Norune); and the length of the line's segments from the rod to
// the float (distp) as a cast starts, retail's elsewhere.
int   SpotFish(int spot, int roll, int kind, int rare_interval);
int   SpotFishCount(int spot, int count);
float SpotLineSegment(int spot);

// Hook: _LOAD_FISHING_DATA: how much farther than its script's the water of FishingLoadFish's spot is fished toward -z.
// At East Harbor the script stands the player where a cast comes down a unit past that edge, and is reeled in at once.
inline constexpr float kEastHarborReach = 20.0f;

float FishingRectReach(int spot);

// _LOAD_FISHING_DATA at spot area: the water it sets (a Queens spot's the canal's tide level, water elsewhere). The spot
// is the one fished until the next load.
float FishingSpotLoad(int area, float water);

// How deep under the water FishingInitFish puts the fish of the spot fished (in Queens, at low tide, the canal floor's);
// depth elsewhere.
float SpotFishDepth(float depth);

// The length FishLineInit and FishLineStep hold the line's segment to (1 to 23, from the rod): distp to the float
// (point 18), and under it, at the spot fished, the length that hangs the bait (3 under the hook) at the fish's depth.
float LineSegment(int segment);

// After EdMoveChara's FishLineStep, the angler at angler turned yaw: at the spot fished, a cast stopped at its canal's
// walls and legs as it flies, and the line paid out from the rod to the float once the rod swings back and forward,
// the float and hook carried farther as it goes; drawn in again as the float comes back to the rod.
void FishLineStepped(const float *angler, float yaw);

// FishingCheckUkiHook, its casting bounds passed: whether the float at uki is reeled in as out of the canal (waiting,
// past its walls, in a leg, or under the bridge the angler stands on); and whether it has settled (over the water,
// only a settled float is reeled in: a long cast may still be flying).
bool FloatOutOfCanal(const float *uki);
bool FloatSettled();

// FishLineStep's float probe, down from 40 over the float: whether the floor it found is over the float, at a canal (a
// deck, a pipe), which the float does not lift onto.
bool FloorOverFloat(float floor);

// The fishing camera at the spot fished: its height, height elsewhere; whether it watches the float in a canal, the
// game's camera walls left out (the canal's banks have none, and the game would back the eye out along it); and there
// its eye kept inside the canal's walls, turned along them.
float FishingCameraHeight(float height);
bool  FishingCameraInCanal();
void  KeepFishingCameraInCanal(dc::game::CCameraFollow &camera);

// After EdMoveChara's fishing step (state chara_fishing): the camera's distance and the angle it turns to as they were
// before a catch's close-up, put back once it ends.
void FishingCatchCamera(dc::game::CCameraFollow &camera, int state);

// The town's fishing spot's collision applied to the count polys _LOAD_FISHING_DATA gathered: its dropped polys taken
// out, then its triangles added, as far as capacity; the new count. DropPolys takes out the polys in the zones (the
// rest kept in order), AddCollision adds triangles, each a poly like the first gathered.
int AddSpotCollision(dc::game::CCPoly *polys, int count, int capacity);
int DropPolys(dc::game::CCPoly *polys, int count, std::span<const FloorDropZone> zones);
int AddCollision(dc::game::CCPoly *polys, int count, int capacity, std::span<const scene::Triangle> triangles);

// The fishing sign's picture, entered with the fixed textures of a town with a spot.
void EnterFishingSign();

// The game's own fishing towns, where only Toan fishes, as the mod has it (MapNo): Norune, Matataki, Muska Lacka and
// East Harbor. Their signs check for the rod (_SITEM_CHECK of ITEM_FISHING_ROD) and without it say their event
// message kNoPoleMessage; an ally walking one has none, and the message says only Toan fishes there
// ("expanded.fishing.only_toan").
inline constexpr int         kToanOnlyFishing[] = {0, 1, 3, 19};
inline constexpr int         kNoPoleMessage = 21;
inline constexpr const char *kOnlyToanKey = "expanded.fishing.only_toan";

// Whether only Toan may fish where the player walks now, and he is not the one walking.
bool AllyKeptFromFishing();

// Hook: _SITEM_CHECK of item, owned its inventory index (or -1): -1 for the rod while AllyKeptFromFishing.
int FishingRodCheck(int item, int owned);

} // namespace expanded
