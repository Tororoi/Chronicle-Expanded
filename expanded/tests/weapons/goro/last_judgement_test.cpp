#include <gtest/gtest.h>

#include "collisiondata.hpp"
#include "expanded/dungeon/dungeon_hooks.hpp"
#include "expanded/enemies/revive.hpp"
#include "expanded/weapons/goro/last_judgement.hpp"
#include "itemdata.hpp"
#include "test_support.hpp"

using expanded::Monster;

namespace {

// Two Mummies in slots 0 and 1, an Enhanced one in 2 and a Werewolf in 3, Goro in play.
class Condemnation : public testing::Test {
protected:
    Condemnation() {
        floor.SetUpModel(0, Monster::MUMMY);
        floor.SetUpModel(1, Monster::MUMMY_ENHANCED);
        floor.SetUpModel(2, Monster::WEREWOLF);
        floor.Spawn(0, 0);
        floor.Spawn(1, 0);
        floor.Spawn(2, 1);
        floor.Spawn(3, 2);
        floor.status().cur_chara = CHARA_GORO;
        floor.status().max_hp[CHARA_GORO] = 200;
        floor.status().defense[CHARA_GORO] = 50;
    }

    ~Condemnation() override { expanded::CondemnationReset(); }

    // A monster's own attack (or its shot) reaching the player.
    void Struck(int monster, int damage, bool blocked = false, bool shot = false, int flags = 0) {
        COLLISION_HIT hit = {};
        hit.kind = 2;
        hit.damage = damage;
        hit.flags = flags;
        hit.owner = shot ? -1 : 200 + monster * 5;
        hit.monster_no = shot ? monster : -1;
        expanded::CondemnationPlayerHit(blocked, hit);
    }

    // What a hit of the player's weapon takes off a monster.
    int Hit(int monster, int amount, bool weapon = true) {
        static char   table[10] = {};
        COLLISION_HIT hit = {};
        hit.owner = floor.status().cur_chara;
        hit.vs_monster = weapon ? table : nullptr;
        return expanded::MonsterHitAmount(floor.unit(), monster, hit, amount);
    }

    expanded::test::TestFloor floor;
};

} // namespace

TEST_F(Condemnation, AddsWhatItsKindDealtBeforeDefense) {
    expanded::test::Wielding hammer(ITEM_WEAPON_LAST_JUDGEMENT);
    EXPECT_EQ(Hit(0, 30), 30);
    Struck(0, 80); // 30 past his 50 defense
    EXPECT_EQ(Hit(0, 30), 110);
    EXPECT_EQ(Hit(1, 30), 110); // another of its kind
    EXPECT_EQ(Hit(2, 30), 110); // and an Enhanced one
    EXPECT_EQ(Hit(3, 30), 30);  // but not a Werewolf
    Struck(1, 20);              // his defense takes all of it
    Struck(2, 15, false, true); // a shot
    EXPECT_EQ(Hit(0, 30), 145);
}

TEST_F(Condemnation, BlockedHitsAndOnesNoMonsterDealtDoNotCount) {
    expanded::test::Wielding hammer(ITEM_WEAPON_LAST_JUDGEMENT);
    Struck(0, 80, true);
    Struck(-1, 80, false, true); // a trap
    EXPECT_EQ(Hit(0, 30), 30);
}

TEST_F(Condemnation, AHitThatHalvesLifeCountsTheHalf) {
    expanded::test::Wielding hammer(ITEM_WEAPON_LAST_JUDGEMENT);
    Struck(0, 10, false, false, 0x80000);
    EXPECT_EQ(Hit(0, 30), 130);
}

TEST_F(Condemnation, OnlyTheHammersHitsThatHurtDoMore) {
    {
        expanded::test::Wielding other(ITEM_WEAPON_GAIA_HAMMER);
        Struck(0, 80); // counts whatever he holds
        EXPECT_EQ(Hit(0, 30), 30);
    }
    expanded::test::Wielding hammer(ITEM_WEAPON_LAST_JUDGEMENT);
    EXPECT_EQ(Hit(0, 30), 110);
    EXPECT_EQ(Hit(0, 0), 0);
    EXPECT_EQ(Hit(0, 30, false), 30); // a thrown item
}

TEST_F(Condemnation, TheInfernoInheritsIt) {
    expanded::test::Wielding inferno(ITEM_WEAPON_INFERNO);
    Struck(0, 80);
    EXPECT_EQ(Hit(0, 30), 110);
    EXPECT_TRUE(expanded::StaysDown(floor.unit(), 0));
}

TEST_F(Condemnation, StartsAgainOnEachFloorItsBackFloorTheSame) {
    expanded::test::Wielding hammer(ITEM_WEAPON_LAST_JUDGEMENT);
    Struck(0, 80);
    floor.SetUpModel(0, Monster::MUMMY); // the monsters load again, through the back floor's door
    EXPECT_EQ(Hit(0, 30), 110);
    expanded::DungeonFloorBuilt();
    EXPECT_EQ(Hit(0, 30), 30);
}

TEST_F(Condemnation, SuperSteveAddsWhatXiaoWasDealt) {
    expanded::test::Wielding steve(ITEM_WEAPON_SUPER_STEVE, ITEM_WEAPON_LAST_JUDGEMENT);
    Struck(0, 80); // Goro's
    floor.status().cur_chara = CHARA_XIAO;
    EXPECT_EQ(Hit(0, 30), 30);
    Struck(0, 25);
    EXPECT_EQ(Hit(0, 30), 55);
}

TEST_F(Condemnation, KeepsUndeadDownWithoutSanctifiersDamageAndAbs) {
    expanded::test::Wielding hammer(ITEM_WEAPON_LAST_JUDGEMENT);
    EXPECT_TRUE(expanded::StaysDown(floor.unit(), 0));
    EXPECT_FALSE(expanded::StaysDown(floor.unit(), 3));
    static char   table[10] = {};
    COLLISION_HIT hit = {};
    hit.owner = CHARA_GORO;
    hit.vs_monster = table;
    EXPECT_FLOAT_EQ(expanded::MonsterWeaponDamage(floor.unit(), 0, hit, 30.0f), 30.0f);
    EXPECT_EQ(expanded::MonsterKillAbs(floor.unit(), 0, 7), 7);
}
