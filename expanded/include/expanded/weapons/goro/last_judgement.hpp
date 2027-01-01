#pragma once

namespace dc::game {
class CMonstorUnit;
struct COLLISION_HIT;
} // namespace dc::game

namespace expanded {

// Last Judgement "Condemnation", inherited by the Inferno: with either in hand, or Super Steve carrying its
// SynthSphere, each of the weapon's hits on a monster takes off as much more life as monsters of its name have dealt
// the wielder on this floor. What they dealt counts before defense (a hit of 80 that 50 defense makes 30 counts 80),
// whatever weapon the wielder held at the time; a hit they blocked or that passed them by does not. Each party member
// has a count of their own, and it starts again on each floor, a floor and its back floor being one. The hammer also
// keeps undead it kills down and doubles the lock-on distance, as Sanctifier does (cross_hinder.hpp), without
// Sanctifier's damage and ABS.
bool CondemnationActive();

// What monsters of a name (MONSTOR::name_no, which an Enhanced kind shares) have dealt chara on this floor.
int CondemnationOwed(int chara, int name_no);

// Hooks: a monster's hit reached the player (BtCheckDamageProc), blocked when the guard took it; the life a hit is about
// to take off a monster (CheckDmg).
void CondemnationPlayerHit(bool blocked, const COLLISION_HIT &hit);
int  CondemnationAmount(const CMonstorUnit &unit, int monster, const COLLISION_HIT &hit, int amount);

// A floor and its back floor were built (DungeonFloorBuilt), or a dungeon visit begins (DungeonStatusReady): not as its
// monsters load, which they do again each way through the back floor's door and in some events.
void CondemnationReset();

} // namespace expanded
