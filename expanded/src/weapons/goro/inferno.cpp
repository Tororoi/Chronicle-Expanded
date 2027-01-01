#include "expanded/weapons/goro/inferno.hpp"

#include <algorithm>
#include <cmath>

#include "character.hpp"
#include "collisiondata.hpp"
#include "dun/gameloop.hpp"
#include "expanded/enemies/enemy_events.hpp"
#include "expanded/enemies/monster_queries.hpp"
#include "expanded/status/poison.hpp"
#include "expanded/weapons/blast.hpp"
#include "expanded/weapons/goro/inferno/cape_flap.hpp"
#include "expanded/weapons/goro/inferno/fire_shot.hpp"
#include "expanded/weapons/goro/inferno/rising_flame.hpp"
#include "expanded/weapons/goro/inferno/smash_blast.hpp"
#include "expanded/weapons/goro/satans_ax.hpp"
#include "expanded/weapons/goro/satans_ax/underworld_shot.hpp"
#include "expanded/weapons/hit_marks.hpp"
#include "expanded/weapons/player_state.hpp"
#include "expanded/weapons/super_steve.hpp"
#include "expanded/weapons/ungaga/mirage/heat_haze.hpp"
#include "itemdata.hpp"
#include "monstorunit.hpp"
#include "userstatus.hpp"
#include "weaponelement.hpp"

namespace expanded {

namespace {

int pulled_frames = 0; // the pull on, without a break
int red_frames = 0;    // of kBurningAuraFogFrames
int shots_seen = 0;    // Xiao's charged pellets let go, as last counted

[[maybe_unused]] const bool kListening = (AddEnemyFloorListener(BurningAuraReset), true);

// The Inferno's pull: Goro's, or Xiao's with its sphere (her hold's and her pellet's).
bool Pulling() {
    return InfernoBurning() && UnderworldStrength() > 0.0f;
}

// Where the pull draws to now: him or her, or her pellet.
bool Centre(float *at) {
    UnderworldCentre centre;
    if (!UnderworldCentreNow(centre)) {
        return false;
    }
    at[0] = centre.x;
    at[1] = centre.low;
    at[2] = centre.z;
    at[3] = 1.0f;
    return true;
}

void Burn() {
    if (NowMonstorUnit == nullptr) {
        return;
    }
    int spared = 0;
    for (int monster = 0; monster < kFloorMonsters; monster++) {
        if (!UnderworldPulling(monster)) {
            spared |= 1 << monster;
        }
    }
    float at[4];
    if (spared == (1 << kFloorMonsters) - 1 || !Centre(at)) {
        return;
    }
    BlastOptions options;
    options.reach = 2.0f * kUnderworldReach / kBlastFalloff[0].reach; // every monster it draws, and more
    options.kick = 0.0f;
    options.spared = spared;
    options.element = WEAPON_ELEMENT_FIRE;
    options.flat = true;
    options.rumble = false;
    options.mark = kBurnMark;
    PlantBlast(*NowMonstorUnit, at, 1, options); // what it takes, BurningAuraAmount says
}

// A colour moved red of the way to the fog's red.
void Redden(unsigned char *colour, float red) {
    for (int c = 0; c < 3; c++) {
        float own = colour[c];
        colour[c] = static_cast<unsigned char>(std::lround(own + (kBurningAuraFog[c] - own) * red));
    }
}

} // namespace

bool InfernoWielded() {
    return Playing(CHARA_GORO) && WeaponWielded(ITEM_WEAPON_INFERNO);
}

int InfernoAttackElement(int kind, int owner, int element) {
    return kind == 1 && owner == 2 && InfernoWielded() ? WEAPON_ELEMENT_FIRE : element;
}

bool InfernoSphere() {
    return UnderworldShotInferno();
}

bool InfernoBurning() {
    return InfernoWielded() || InfernoSphere();
}

bool SatansAxFlame() {
    return (Playing(CHARA_GORO) && WeaponWielded(ITEM_WEAPON_SATAN_S_AX)) || (UnderworldShotActive() && !UnderworldShotInferno());
}

void BurningAuraStep() {
    SmashBlastStep();
    if (!MonstersStepping()) {
        return;
    }
    if (InfernoSphere()) {
        // Hers rises while she holds the slingshot drawn, and flares and dies down as a charged pellet leaves it.
        RisingFlameLookAs(FlameLook::kOrange);
        if (UnderworldShotsFired() != shots_seen) {
            shots_seen = UnderworldShotsFired();
            RisingFlameFired();
        }
        RisingFlameStep(UnderworldShotDrawn(), false, FireShotsFlying());
    } else if (SatansAxFlame() && UnderworldShotActive()) {
        // Satan's Ax's pink red on her as on the Inferno's sphere: rising while she holds the slingshot drawn, flaring
        // and dying down as a charged pellet leaves it.
        RisingFlameLookAs(FlameLook::kPink);
        if (UnderworldShotsFired() != shots_seen) {
            shots_seen = UnderworldShotsFired();
            RisingFlameFired();
        }
        RisingFlameStep(UnderworldShotHolding(), false, FireShotsFlying());
    } else if (SatansAxFlame()) {
        // Satan's Ax's pink red around Goro as his pull is on.
        RisingFlameLookAs(FlameLook::kPink);
        bool pulling = UnderworldStrength() > 0.0f;
        RisingFlameStep(pulling, pulling && UnderworldStrength() >= 1.0f);
    } else {
        RisingFlameLookAs(FlameLook::kOrange);
        RisingFlameStep(Pulling(), Pulling() && UnderworldStrength() >= 1.0f);
    }
    CapeFlapStep();
    if (!Pulling()) {
        pulled_frames = 0;
        red_frames = std::max(0, red_frames - kBurningAuraFogFrames / kBurningAuraFogFade);
        if (BurningAuraHaze() > 0.0f) {
            mirage::HazeStep();
        }
        return;
    }
    red_frames = std::min(kBurningAuraFogFrames, red_frames + 1);
    if (BurningAuraHaze() > 0.0f) {
        mirage::HazeStep();
    }
    if (++pulled_frames % kBurningAuraFrames == 0) {
        Burn();
    }
}

float BurningAuraRed() {
    return static_cast<float>(red_frames) / kBurningAuraFogFrames;
}

float BurningAuraHaze() {
    return std::clamp((BurningAuraRed() - kBurningAuraHazeFrom) / (1.0f - kBurningAuraHazeFrom), 0.0f, 1.0f);
}

bool InfernoFireproof(const COLLISION_HIT &hit) {
    return InfernoBurning() && (hit.flags & kFireElementBit) != 0;
}

int BurningAuraAmount(const CMonstorUnit &unit, int monster, const COLLISION_HIT &hit, int amount) {
    if ((hit.weapon_flags & kBurnMark) == 0 || amount <= 0) {
        return amount;
    }
    return std::max(1, (unit.monster[monster].max_hp * kBurningAuraPercent + 99) / 100); // rounded up, as the game's hits
}

bool BurningAuraFeared(CMonstorUnit &unit, int monster) {
    if (!Pulling() || &unit != NowMonstorUnit || !UnderworldPulling(monster)) {
        return false;
    }
    float at[4], centre[4];
    unit.chara[monster][0].GetPosition(at);
    return Centre(centre) && std::hypot(at[0] - centre[0], at[2] - centre[2]) > kBurningAuraBrave;
}

void BurningAuraLight(float *ambient, float (*colours)[4]) {
    float red = BurningAuraRed();
    if (red <= 0.0f) {
        return;
    }
    for (int c = 0; c < 3; c++) {
        float scale = 1.0f + (kBurningAuraLight[c] - 1.0f) * red;
        ambient[c] = std::min(255.0f, ambient[c] * scale);
        for (int row = 0; row < 4; row++) {
            colours[row][c] = std::min(255.0f, colours[row][c] * scale);
        }
    }
}

void BurningAuraFog(float *fog_rate, unsigned char *fog_colour) {
    float red = BurningAuraRed();
    if (red <= 0.0f) {
        return;
    }
    // A floor without fog keeps none: its colour alone carries the red.
    if (fog_rate[1] > fog_rate[0]) {
        float pull = 1.0f + (kBurningAuraFogPull - 1.0f) * red;
        fog_rate[0] *= pull;
        fog_rate[1] *= pull;
    }
    Redden(fog_colour, red);
}

void BurningAuraBackground(unsigned char *background) {
    Redden(background, BurningAuraRed());
}

void BurningAuraFlameDraw() {
    if (InfernoBurning() || SatansAxFlame()) {
        RisingFlameDraw();
        FireShotsDraw();
    }
}

void BurningAuraHazeDraw() {
    if (BtEventMode == 0) {
        mirage::HazeDrawOver(CharaMain.pos, BurningAuraHaze(), kBurningAuraHazeSway);
    }
}

void BurningAuraWeaponLight(const CCharacter &character, float *ambient) {
    if (&character != NowWeapon || !InfernoWielded()) {
        return;
    }
    float red = BurningAuraRed();
    for (int c = 0; c < 3; c++) {
        ambient[c] += kBurningAuraTint[c] * red;
    }
}

void BurningAuraReset() {
    RisingFlameReset();
    CapeFlapReset();
    pulled_frames = 0;
    red_frames = 0;
    shots_seen = UnderworldShotsFired();
}

} // namespace expanded
