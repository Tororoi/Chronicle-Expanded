# Changelog

This list gives each change from the original Dark Cloud in Chronicle-Expanded, by type of change.
In each section, the changes of this repository come first. The changes of the upstream PC port,
[Chronicle](https://github.com/TheMoonPeople/Chronicle), come after them, below "From Chronicle".

## Platforms and packaging

- At launch, the game updates data that an older version extracted. If the code that builds an Expanded file changed, the game builds that file again. Thus, fixes such as the low-tide fishing area in Queens reach your current installation.

### From Chronicle

- Native PC port for Linux, macOS (Apple Silicon) and Windows. It uses SDL3 and Vulkan.
- The game plays from your own PAL or NTSC disc image. At the first start, it asks for the image and extracts the files.
- Flatpak package for Linux.
- Game icons for each platform.
- After the game extracts your disc, the window shows the lamp icon of the memory card. On Windows, you also get a Dark Cloud shortcut with that icon.
- Nintendo Switch port (homebrew, Vulkan).
- Discord Rich Presence shows the character and the town or dungeon floor. A setting turns it on or off.

## Display and graphics

- Gold Bullion has its own model in the dungeon (chests and drops): a gold bar with bevelled edges. When it comes out of a chest, its polished gold reflects the room.

### From Chronicle

- The game runs at any window size or resolution, in a window or full screen. The Resolution row lists each display mode.
- Widescreen: the 3D view fills the window. The dungeon HUD and the town clock are in the corners of the window. A setting keeps the 4:3 letterbox.
- Full-screen 4:3 cutscene pictures and full-size menu pictures stretch to the edges of the window.
- The Interface Size setting changes the size of the HUD and the menus.
- The game also runs at 60 Hz with PAL data, without the 50 Hz speed-up of PAL.
- Motion is smooth at high frame rates. There are V-Sync and Frame Limit settings.
- An FPS counter (F3) uses the font of the game. A setting selects what it shows.
- Anisotropic texture filtering.
- Depth of field, heat haze and water refraction show at full resolution, without the block pattern of the original game. The heat haze increases smoothly to the horizon.
- Optional settings show far town buildings, villagers and dungeon monsters in full detail and with their shadows. The haze of the town makes them softer.
- Georama mode shows town parts at the same level of detail as when you walk. The part on the cursor shows at the highest level.

## Controls

### From Chronicle

- Keyboard and mouse: the mouse turns each camera, and WASD walks in first person. Zoom with the mouse wheel is optional. You can adjust the vertical return of the camera.
- The Bindings page in Options changes the keys and mouse buttons.
- The mouse is a pointer in the Options, Register Name, pause menu and save screens.
- Gamepad sticks respond as on a DualShock 2. There are sensitivity and invert settings.
- Gyro camera: off, always on, on in first person, or on while you hold a button.
- DualSense: the touchpad is the menu mouse, and the lightbar shows the life of the active character. The player light and the rumble strength also operate.
- A click of the DualSense or DualShock 4 touchpad is Select.
- The game supports the Steam Controller (2026).
- Button symbols agree with the pad that you use, or are the original symbols. The sets are PS3, PS4, PS5 (in colour), Xbox, Switch, Steam Deck, Steam Controller and keyboard.

## Audio

### From Chronicle

- Mono, stereo or surround sound (stereo spread to 5.1), and a master volume.
- Custom soundtrack: `soundtrack.json` replaces the tracks of the game with your own WAV, FLAC or Ogg recordings.

## Saves

### From Chronicle

- There are no memory cards. Each save is a file in its own numbered folder, and the limit of 12 saves is gone.
- You can copy in saves from a PCSX2 memory card export by hand.
- The options of the game are global. They are not in each save.
- Autosave: the game saves when you arrive in a town and when each dungeon floor starts.
  - This save has its own slot, "Auto", at the top of the list.
  - If you load the autosave of a floor, you enter that dungeon on that floor.
  - A setting on the Game page turns autosave off.

## Text and languages

### From Chronicle

- Message text is sharp. It uses a TrueType font (the Dark Cloud Compendium Community Font). The Text Font setting brings back the original bitmaps.
- JSON files, one set for each language, can replace the game text. You export them from your own disc.
- Menu captions, area name cards, floor banners and boss names show as sharp text in each language.
- Shadow settings for Text, Symbol, Area Name, Floor Label and Boss Name.
- The language selection shows only the languages on the disc. NTSC plays in American English and has no selection.
- The dungeon floor number is below the word "Floor" on the plate, not on top of it.

## Options

### From Chronicle

- A new settings screen has Game, Display, Audio, Controls, Text, Accessibility and Bindings pages. Changes apply immediately and are the same for all saves.
- Always Win QTEs (Accessibility): button-prompt events play, but the result is always perfect.
- Quit Game action.
- The title screen has an Exit row, which asks you before it closes the game.
  - The four rows of the title screen show in each language, in a font made from the painted capitals of the title.
  - Quit in the pause menu asks you first. It then goes to the title screen, not to the desktop.

## Fixes

- In first person, Xiao's pellets fly as fast as in third person. In the original game, they fly at 70% of that speed.
- When a character holds up a caught fish, the hook is in the mouth of the fish. In the original game, the hook can come out through the head of a small or flat fish, such as the Gummy. This also applies to the Moon Ray, the Flap Flap and the Pupfish.

### From Chronicle

- Treasure chests use the item rate list of their dungeon. Thus, the Flapping Duster, Goddess Ring and Aga's Sword can drop.
- Sixteen regular monsters that never dropped anything now drop money and items (Hornet, Ghost, Lich, Cave Bat, Gol, Sil and others).
- You keep Treant's chests if you complete Matataki's river before forest floor 8.
- The Broken Dagger glitch in the item shop is gone.
- The blast of a bomb throws the player away from the bomb, not always in the same direction.
- On the PAL disc in English, the weapon icon of the HUD keeps its colours after you close a menu.
- On the PAL disc, Carrot, Potato Cake, Minon, Battan and Petite Fish go on the hook as bait. Before, the game used up the bait and the hook stayed empty.

## Game mechanics

- Floor 18 of the Gallery of Time is now the Dark Shrine, the room of the opening where the Dark Genie returns.
  - On your first visit, the cult dances around the urn, as in the opening. Then its leader and one of her dancers attack Toan in a quick-time duel. If you miss a button, the duel starts again.
  - After the duel, 35 Curse Dancers stand in a ring around the urn. They all attack at the same time. They drop no items.
  - When you defeat them, the shrine is calm and has no monsters.
  - The floor list and the card at the entrance show its name.
  - Its music is the music of the same room in the opening.
  - A chest next to the ladder always holds the Clock Hands, which open the way to floor 19. It opens as a dungeon chest does. The chest is full again at each visit.
  - After the fight, you leave it as you leave any dungeon floor: through the clock, or with Leave Dungeon in the menu. You cannot save there.
  - The Atla of this floor are now on floors 14 to 17.
- A hit on a frozen player stops the freeze.
- You can sell the Fruit of Eden or throw it away.

### From Chronicle

- Element Quick Select (off by default): in a dungeon, D-pad Up selects the element of the equipped weapon.

## Weapons

- Weapon Abilities option (Options, Expanded page), on by default.
  - When it is off, the special abilities below are off, and SynthSpheres give Super Steve nothing. The weapons work as in the original game.
  - A weapon keeps what it got when it was made or built up.
- A blast hits each monster in range one time. A monster near a different monster does not also take the hit of that monster. This applies to all blasts, such as those of Big Bang and the Sword of Zeus.
- The Heal ability heals every 3 seconds, not every 4 seconds.
- A charge shot from Ungaga wears his weapon only when he fires it, not again at each hit.
- New Confuse ability: 5% of hits confuse a monster for 20 seconds, and it attacks other monsters. It has no effect on bosses. The SynthSphere of a weapon passes the ability on.
- Xiao's charged shots start to charge when she starts to draw the slingshot.
  - This applies to the Matador, the Dragon's Y and the Spirit Beast cat. It also applies to Big Bang and the Sword of Zeus on Super Steve.
  - The shots of the Matador, the Dragon's Y and the cat cost 2 times the WHP of an ordinary shot. Heaven's Cloud's Typhoon on Super Steve also does.
  - The Steel Slingshot's half cost at low WHP also becomes 2 times as large for these shots.
- With an empty SynthSphere in its first slot, a weapon can Status Break below +5. You get an empty SynthSphere from a shooting star (see the Star Breaker).
  - The empty sphere does not change the level or the stats of the weapon, and adds nothing to the new sphere.
  - The Status Break uses up the empty sphere and the weapon. The confirmation tells you this.
  - The weapon menu tells you that an empty SynthSphere fits only the first slot. The description shows "no weapon" as its weapon.

### Weapon abilities

The weapons of each character are in the order of the game. "Ability" is what Expanded gives the weapon. "On Super Steve" is what Super Steve gets from the SynthSphere of that weapon. A dash shows that there is no ability yet. The Weapon Abilities option turns all of them off.

Terms in these tables:

- **When you own** a weapon: it is in hand, in a bag or in storage.
- **Shot that you hold**: Xiao draws the slingshot and does not release it.
- **WHP**: weapon hit points.
- **Units**: the distance units of the game.

#### Toan

| Weapon | Ability | On Super Steve |
|---|---|---|
| Dagger | — | — |
| Baselard | **Heavy Hand**: Each hit throws the monster back approximately 17 units. | Each pellet throws the monster back the same distance. |
| Gladius | **Jacket Hunter**: A Master Jacket that Toan kills with the Gladius gives 4 times its ABS. | A Master Jacket that Xiao kills gives 4 times its ABS. |
| Wise Owl Sword | **Wise Owl Always Knows**: When you own this sword, a line at the bottom of the screen tells you which key a monster has. The keys are the Shiny Stone, Red Berry and Pointy Chestnut. The line shows when the nearest monster with a key comes within 500 units.<br>**Wise Owl's Key**: With this sword in hand, the locked-room doors in Wise Owl Forest open without the Mustache Key. | Wise Owl's Key. |
| Crysknife | **Crystal Affinity**: With the Crysknife in hand, thrown elemental gems do 2 times the damage.<br>**Circle Amplifier**: If you own a Crysknife or a Magical Hammer, each magic circle has 2 times the effect. If you own both, it has 3 times the effect. The attack increase lasts 60 or 90 seconds, and monsters are enraged for 10 or 15 seconds. Changes to money, WHP and stats are 2 or 3 times as large. The WHP-loss circle decreases WHP to 1. The ABS-max and WHP-cure circles apply to the equipped weapon of each party member (2 times) or to all carried weapons (3 times). An ABS-max circle never decreases the ABS of a weapon that the Macho Sword trained above its maximum. | Crystal Affinity. |
| Antique Sword | **Treasure Sense**: With this sword in hand, the minimap shows all closed chests on the floor, as the Magical Crystal does. A yellow circle with a pale yellow centre shows that a chest is real, not a mimic. A big chest has a larger circle.<br>The sword costs 12000 in a shop (before: 800) and sells for 3000 (before: 200), plus the price of its attachments. Its SynthSphere also sells for 3000. | The minimap shows all closed chests and identifies the real ones. |
| Buster Sword | **Buster Boost**: Each anti-monster stat that an attachment increases gets 1 more point on this sword. All attachments count: the Dinoslayer to the Mage Slayer, gems, the Sun and SynthSpheres. The point applies to stats, damage, build-ups and level-ups.<br>**Buster Slot**: A weapon with the SynthSphere of this sword gets 1 more regular attachment slot. If you remove the sphere, the attachment in that slot moves to an empty regular slot. If all slots are full, it moves to the slot of the sphere. | Buster Boost for Super Steve's own attachments while he has the sphere. He keeps the points when a level-up absorbs them. His extra slot doubles the attachment in it. |
| Kitchen Knife | **Spring's Blessing**: When Toan steps into a healing spring, the knife is blessed for 60 seconds. The blade and its reach become 3 times as long, and the attack becomes 2 times as high. The time does not decrease while he stands in the spring. Each step into the spring also fills the WHP of the knife. | Super Steve fires Aquamarines. Each hit throws the monster back half as far as a Baselard pellet. |
| Tsukikage | **Quick Draw**: Same as the Small Sword.<br>**Moonlit Focus**: Charge attacks charge 2 times as fast (lunge approximately 0.25 seconds, whirlwind approximately 0.75 seconds).<br>**Moonlit Bait**: When you own this sword, at night each fish that likes your bait a little acts as if the bait is its favourite. It sees the bait, nibbles and bites as often. The Mardan swords also turn the Garayans and the Umadakara as often as with a favourite bait. A fish that does not take a bait still does not take it. | Quick Draw. Pellets fly 2 times as fast. |
| Sun Sword | **Solar Harvest**: With this sword in hand, each monster that you defeat has a 1% chance to drop a Sun attachment. A monster with a key or a different set drop still drops that item.<br>**Solar Flash**: Hold guard for 1.5 seconds. The room becomes dark, the blade becomes white and a gold glow grows on the hilt. The next swing makes a white flash. Each monster within 300 units takes a light hit (a quarter of the attack, no element) and is thrown back. All monsters on the floor except bosses are then blind for 5 seconds, and their guard blocks nothing. The flash costs 5 WHP, and Endurance, Durable and Fragile apply. You lose the charge if you do not use it in 10 seconds. | Solar Harvest. Solar Flash charges in 2 seconds, and the flash occurs where the next pellet lands. The monster that the pellet hits takes the pellet damage, not the light hit. |
| Serpent Sword | These abilities start when you defeat the Killer Snake. After that, the sword can break.<br>**Snake Slayer**: One hit kills Auntie Medu (also Enhanced).<br>**Snake Charmer**: While Toan guards, the ghost of the Killer Snake's head rises above him and hisses. Monsters do not come nearer than 70 units, and do not fire or charge. They move back to 110 units and then come in again. When a monster first comes near the snake, its current action stops. Monsters that have no motion to move back stagger, then stand still until the guard stops. Bosses only stop their approach. Mimics obey the snake after they leave their chest. | Super Steve's pellets kill Auntie Medu with one hit. Xiao's guard brings the snake. |
| Macho Sword | **Overtraining**: When you own this sword, the ABS of each weapon can increase to 2 times its maximum. The extra ABS goes to the next level. For example, a weapon at 116/100 starts its new level at 16.<br>**Pumped Up**: Each monster that falls while Toan has this sword in hand multiplies his attack by 1.1, without a limit. A monster that gets up again (a Mummy, a Gacious) counts each time. His arms and hands grow, up to 15 monsters. The effect continues through the back floor and a change of member. It stops on a new floor or when his weapon changes. | Pumped Up for Xiao's pellets. Super Steve wears Macho's hat and has the arms of the Macho Sword. The arms grow with the count, up to 15 monsters. |
| Shamshir | **Swift Strikes**: The 5 combo swings are 4/3 as fast. Charge attacks do not change. | The draw is 1.6 times as fast, and the shot fires sooner. |
| Heaven's Cloud | **Quick Draw**: Same as the Small Sword.<br>**Moonlit Focus**: Same as the Tsukikage.<br>**Typhoon**: Continue to hold the charge after the whirlwind is ready. The sword grows up to 3 times its size in 4 seconds, and a flash shows when it is at full size. The whirlwind grows by the same quantity. When it starts, it hits each monster in its reach and throws it out of that reach. | Quick Draw, and pellets that fly 2 times as fast. Typhoon: hold a drawn shot to charge it in 2 stages, each with a flash. The pellet grows up to 8 times its size and does up to 1.5 times the damage. Where it lands, a wind blast 60 to 160 units wide hits all monsters in it and throws them to its edge. |
| Lamb's Sword | **Pack Leader**: The sword is in wolf form at half its WHP or less. Werewolves and White Fangs on the floor are then Toan's allies. Each one attacks the nearest other monster within 300 units, and cannot hurt Toan or another wolf. The monsters that it hits attack it. With no monster near, the wolves walk to Toan and stand around him. In lamb form, a wolf's blow on his guard wears the sword as much as 5 swings. | Pack Leader, which uses Super Steve's own WHP. **Wolf Steve**: At half his WHP or less, he changes as the sword does. He gets the wolf head and paws of the sword. |
| Dark Cloud | **Guard Crush**: With this sword in hand, a monster's guard does not stop Toan's hits. The monster still raises its guard. | A monster's guard does not stop Xiao's shots. |
| Brave Ark | **No Fool's Gold**: Same as the Dusack.<br>**Hero's Courage**: With this sword equipped, monsters cannot freeze, poison, curse or goo Toan. A hit with one of these ailments does not use up an amulet. An ailment that he already has, or gets from an item, goes away immediately. | No Fool's Gold, and Hero's Courage for Xiao. |
| Big Bang | **Solar Harvest**: Same as the Sun Sword.<br>**Lock-on**: You can lock on from 2 times as far, as with the Cross Hinder.<br>**Detonate**: An explosion at Toan's feet replaces the whirlwind. Monsters within 10, 25, 40 or 50 units take 4, 3, 2 or 1 times the attack. They are thrown back approximately 50 units. The explosion has no element, and a guard does not stop it. It costs 20 WHP.<br>The guard charge is Solar Flash at half the attack. If you are locked on, a giant copy of the blade also shows above the target. The first swing drops it, and it causes the explosion, the flash and the blindness (20 WHP). If you are not locked on, you get only the flash (5 WHP).<br>Explosions cannot hurt the character who has the sword. Each explosion rumbles the controller. | Solar Harvest and the lock-on distance.<br>Detonate: guard for 3 seconds while you are locked on, and a giant bomb shows above the target. It drops when you release the guard, and a guard does not stop its blast (20 WHP). If you are not locked on, you get only the flash (5 WHP).<br>A shot that you hold for 1 second is a bomb with half the strength of the drop, which a guard can stop (10 WHP). All other shots are small bombs. |
| Atlamillia Sword | **Swift Strikes**: Same as the Shamshir.<br>**Fine Fare**: Same as the 7 Branch Sword.<br>**Atlamillia Insurance**: When you own this sword and a weapon breaks in a dungeon, its SynthSphere goes into an Atla on a random floor of that dungeon. The sphere has 10% of the weapon's stats at +0, and 10% more for each level, up to 50% at +4. You lose its attachments. The Atla is there each time you visit that floor until you pick it up. Your save keeps it. | Swift Strikes (the faster draw and shot) and Fine Fare. |
| Mardan Eins | **Fishing**: When you own this sword, the Garayans (Mardan and Baron) and the Umadakara turn toward you while you fish. They turn every 4 seconds for a bait that they like fully, and every 8 seconds for a bait that they half like. Fish that do not take the bait do not turn.<br>**Fish Summon**: Hold guard for 1 second to call a fish out of ripples in front of Toan. The fish is a random kind from your fishing records, at the size of your best catch.<br>It swims to the nearest monster, hits it one time and goes away. With no monster near, it swims around Toan. It leaves after 20 seconds, or when a monster's shot hits it. Only 1 fish can be there at a time.<br>The hit uses the abilities, anti-monster stats and selected element of the sword. Its damage is the attack × the fishing points of the fish ÷ 14. For the Umadakara and the Garayans, divide by 28.<br>The Kaiji swims at 2 times the usual speed. The Hamahama, Heela, Umadakara and Opah swim at 1.5 times, and the Bon, Piccoly and Tarton at 0.5 times. The Manbo lies on its side and drifts at 0.1 times. | Fish Summon from Xiao's guard, with Super Steve's attack. |
| Mardan Twei | **Fishing**: When you own this sword, the Garayans and the Umadakara turn toward you as with the Mardan Eins, but every 3 seconds. Each fish in a fishing spot gets a second chance to be a Garayan. The chance is the same as at the Garayan spots at that time of day, and 1 in 5 of these is a Baron Garayan.<br>**Fish Summon**: Same as the Mardan Eins, with up to 2 fish at a time. Each fish has its own 20 seconds. Release the guard before you call the next fish. | Fish Summon from Xiao's guard, with up to 2 fish at a time. |
| Arise Mardan | **Fishing**: When you own this sword, the Garayans and the Umadakara turn toward you as with the Mardan Eins, but every 2 seconds. Each fish also gets the second chance of the Mardan Twei to be a Garayan.<br>**Giant fish**: All fish are larger, up to 1.5 times the maximum size of their kind. Large fish grow more than small fish. A larger fish gives the fishing points for its size.<br>**Max Magic**: Your best catch of each kind of fish increases the Max Magic of this sword. A catch at the original maximum size of its kind adds 1. A catch at 1.5 times that size adds 35 or 36, or 117 for a Mardan or Baron Garayan. All fish except the Garayans have an equal share. The last tenth of that range adds half of the total. The last centimetre alone adds a fifth. With all records at 1.5 times, Max Magic goes from 120 to 999. The fishing records keep only the best catch of each kind.<br>**Fish Summon**: Same as the Mardan Eins, with up to 3 fish at a time. Each fish has its own 20 seconds. Release the guard before you call the next fish. | Fish Summon from Xiao's guard, with up to 3 fish at a time. |
| Aga's Sword | **Defensive Legacy**: With this sword equipped, Toan has 15 more defense, in addition to the defense from food. The menus show it. | Xiao has 15 more defense. |
| Evilcise | **Jealous Soul**: With this sword equipped, Toan is cursed and gets no other harmful ailment. If you remove the curse with holy water, he is poisoned and has 1 HP left. The curse comes back on each floor and after a revival. It stops when you unequip the sword or he leaves the dungeon. | Xiao is cursed in the same way. |
| Small Sword | **Quick Draw**: The first combo swing has no wind-up and lands approximately 0.2 seconds sooner. | The shot fires immediately when you release the button. The shot gauge fills almost immediately. |
| Sand Breaker | **Rough Counter**: Press X while Toan guards. If a blow meets the guard in the next 0.1 seconds, he blocks it without a push back. This includes blows that break a guard. He immediately swings back for 2 times the damage, without the wind-up, and throws the monster back approximately 5 units. A shot goes back to the monster that fired it.<br>If no blow comes in that time, Toan stops the guard and makes a usual swing. If you press too early, a monster can hit him during that swing. If you press too late, the block is an ordinary block. | Rough Counter for Xiao. The counter is an immediate shot for 2 times the damage. If no blow comes, she fires an ordinary shot. |
| Drain Seeker | **Blood Scent**: With this sword in hand, the minimap shows all monsters on the floor, as the Magical Crystal does. A mimic in its chest shows as a monster. | The minimap shows all monsters and all mimics. |
| Chopper | **Utility Knife**: Hits on organic monsters do 1.5 times the damage. An organic monster that it kills gives 1.5 times its ABS. Organic monsters are all beasts (also Dran, Master Utan and Minotaur Joe) and all plants. | The same for Super Steve's pellets. |
| Choora | **Armor Piercer**: With this sword in hand, hits on armored monsters do 2 times the damage. An armored monster that it kills gives 2 times its ABS. Armored monsters are the Crabby Hermit, the Living Armor, the Black Knight and his mount, Arthur, Alexander, the Steel Giant, the Pirate's Chariot, the Moon Bug, the Statue, the Statue Dog, the Golem, the Titan, Gol, Sil, Rockanoff, Blizzard and Nikapous. | Armor Piercer for Xiao's shots and kills. |
| Claymore | **Greatsword**: The Claymore is 1.8 times its original size, and its reach increases by the same ratio. Each hit throws the monster back, as with the Baselard. | Each pellet throws the monster back, as with the Baselard. |
| Maneater | **Blood Price**: With this sword equipped, Toan is cursed again on each floor. Holy water removes the curse without a penalty. While the WHP gauge blinks, the sword takes 1 HP from Toan each second to repair 1 WHP. It never takes his last HP. | Xiao is cursed in the same way, and Super Steve takes her HP to repair himself. |
| Bone Rapier | **Skeleton Key**: With this sword in hand, the bone doors in Divine Beast Cave open without the Bone Key.<br>**Gravedigger**: With this sword in hand, monsters that you kill do not get up again. This applies to the undead that revive (Mummies, Master Jackets, Gacious, Silver Gears, Horn Heads). It also applies to monsters that Harder Enemy AI revives. | Skeleton Key and Gravedigger. |
| Sax | **Fine Fare**: With this sword in hand, item chests give Premium Water, not water. They give Premium Chicken, not Bread or Cheese. | Fine Fare. |
| 7 Branch Sword | **Swift Strikes**: Same as the Shamshir.<br>**Fine Fare**: Same as the Sax. Also, 1 in 4 Repair Powder chests gives Auto Repair Powder.<br>**Sevenfold Rite**: This sword cannot Status Break below +7. From +7, its SynthSphere keeps 77% of its stats, elements and anti-monster values, not 60%. The weapon menu tells you this. | Swift Strikes (the faster draw and shot) and Fine Fare. |
| Dusack | **Swift Strikes**: Same as the Shamshir.<br>**Fine Fare**: Same as the Sax. Also, Treasure Keys become Gold Bullion.<br>**No Fool's Gold**: The guard that mimics and king mimics have when they wake does not stop your hits. Their usual guard, and the short time after a hit, still stop hits. | Swift Strikes (the faster draw and shot), Fine Fare and No Fool's Gold. |
| Cross Hinder | **Sanctifier**: With this sword in hand, hits on undead monsters do 2 times the damage. An undead monster that you kill gives 2 times its ABS and does not get up again. You can lock on from 2 times as far. | Sanctifier, its lock-on distance and Gravedigger (see the Bone Rapier). |
| 7th Heaven | **Guard Crush**: Same as the Dark Cloud.<br>**Divine Guard**: With this sword in hand, Toan's guard blocks all monster attacks and shots. This includes heavy blows that usually break a guard. His guard stays up through each block. Without a guard, heavy blows throw him back but do not knock him down. | Guard Crush, and Divine Guard for Xiao. |
| Sword of Zeus | **Solar Harvest**: Same as the Sun Sword.<br>**Lock-on**: You can lock on from 2 times as far, as with the Cross Hinder.<br>**Lightning**: Charge the sword with the guard, as for Solar Flash. This flash has no hit of its own. If you are locked on, a giant copy of the blade shows above the target. The first swing drives it into the ground and calls a bolt on the target. Each later swing of the combo calls one more bolt. If you are not locked on, the swing calls a bolt on each of the 6 nearest monsters within 300 units.<br>Monsters within 8, 20, 32 or 40 units of a bolt take 4, 3, 2 or 1 times the attack. A bolt always has the thunder element, and a guard does not stop it. A monster that is immune to thunder takes no damage. A bolt, or a group of bolts from one swing, costs 10 WHP.<br>The charge attack is always the lunge. If you hold it 3 seconds longer, Toan jumps 1.5 times as high and a bolt lands with him. | Solar Harvest and the lock-on distance.<br>Lightning: guard for 3 seconds. If you are not locked on, the next shot calls a bolt where it lands. If you are locked on, each shot that hits a monster in the next 5 seconds calls a bolt on it. A shot that you hold for 1 second also calls a bolt where it lands. A shot that calls a bolt does no damage itself. |
| Chronicle Sword | **Swift Strikes**: Same as the Shamshir.<br>**Fine Fare**: Same as the 7 Branch Sword. | Swift Strikes (the faster draw and shot) and Fine Fare. |
| Chronicle 2 | When you own this sword, attached SynthSpheres can increase the attack and magic of a weapon above its usual maximum. A level-up that absorbs the spheres still stops at the maximum. | — |

#### Xiao

| Weapon | Ability | On Super Steve |
|---|---|---|
| Wooden Slingshot | — | — |
| Steel Slingshot | **Endurance Up**: While the WHP gauge blinks, each shot wears this slingshot half as much. Durable and Fragile still apply. Each level-up adds 2 endurance, not 1, and 2 times the usual increase of maximum WHP. | The half wear at low WHP. |
| Bandit Slingshot | **Steal Shot**: When Xiao steals from a monster that has a projectile, she also steals the projectile. All her pellets then become that projectile, with its element and effects, at 2 times the pellet's attack. This continues until she steals a different projectile or the floor ends. The item notice tells you about the projectile. She cannot steal a self-destruct attack. | Steal Shot. |
| Steve | — | — |
| Bone Slingshot | **Skeleton Key** and **Gravedigger**: Same as the Bone Rapier. | Skeleton Key and Gravedigger. |
| Hardshooter | **Ricochet**: A pellet that hits a monster sends a second pellet to the nearest other monster within 120 units. If no monster is that near, the direction is random. The second pellet does the same damage. It does not hit the first monster and does not ricochet again. A pellet that hits a wall does not ricochet. | Ricochet. |
| Double Impact | **Double Impact**: Each shot is 2 pellets side by side, each with 3/4 of the attack. Each pellet uses the abilities of the weapon independently. Both ricochet as with the Hardshooter, to different monsters. | Double Impact. |
| Dragon's Y | **Lock-On Distance**: Same as the Flamingo.<br>**Speed**: While she is locked on, Xiao moves 1.3 times as fast.<br>**Gemron ball**: Hold a shot for 1 second to fire the Gemron ball of the selected element, for 1.5 times the damage. With no element, it is the ball of the Black Dragon. The ball uses the abilities of the weapon, does not cause its own ailment, and throws the monster back. | The lock-on distance, the speed and the Gemron ball. |
| Divine Beast Title | **Lock-On Distance**: Same as the Flamingo.<br>**Speed**: Same as the Dragon's Y.<br>**Spirit Beast**: Hold a shot for 0.5 seconds to send Xiao's cat out of the pellet. The cat walks to the monster that she is locked on to, or to the nearest one, and pounces. It hits one monster one time, for the pellet's damage plus the weapon's attack, with the weapon's element. A guard does not stop the hit. The monster staggers and is pushed back. The cat then goes away.<br>The cat waits near a mimic in its chest and pounces when the mimic comes out. With no monster, the cat sits. It goes away after 20 seconds, at an event, or when you change the character or weapon.<br>**Monster changes for the cat**: Mimics wake with a guard. Before, no hit could touch them. Blizzard, Sam and Billy use the hit areas of Titan and Mr. Blare. All hit areas of Minotaur Joe take the full hit of the cat. | The lock-on distance, the speed and the cat. |
| Angel Shooter | **Lock-On Distance**: Same as the Flamingo.<br>**Speed**: Same as the Dragon's Y.<br>**Spirit Beast**: Same as the Divine Beast Title, but the cat has Dran's wings and is 1.1 times the size. It pounces from 50 units, not 30, and steers in the air. Near a mimic in its chest, it still pounces from 30 units.<br>**Guardian Grace**: While Xiao guards, the Heal ability of the slingshot heals each second. | The lock-on distance, the speed, Guardian Grace and the cat. The cat has a cape and mask in the colour of the selected element, not wings. |
| Flamingo | **Lock-On Distance**: With the Flamingo in hand, you can lock on from 2 times as far. This also applies to the slingshots built from it (Dragon's Y, Divine Beast Title, Angel Shooter, Angel Gear).<br>**Bait Flamboyance**: For each Flamingo that you own, up to 3, fish see all baits from 10 units farther. | The lock-on distance. |
| Matador | **Charging Bull**: Hold a shot for 1 second to charge it. The pellet then does 1.5 times the damage, and a guard does not stop it. It pushes the monster back, as Goro's hammer swing does. It flies as an orange copy of the slingshot. | Charging Bull, with a copy of Super Steve. |
| Super Steve | With a SynthSphere, Super Steve gets the ability of its weapon, as the "On Super Steve" column tells you. The dungeon screen shows the icon of that weapon. With the sphere of a slingshot, he fires the pellets of that slingshot. | — |
| Angel Gear | **Lock-On Distance**: Same as the Flamingo.<br>**Speed**: Same as the Dragon's Y.<br>**Guardian Reflector**: While Xiao guards, a giant gold copy of the slingshot stands in front of her. It turns to the nearest shot that comes at her, or to the nearest monster. It catches shots and fires them back at the nearest monster. The hit uses the slingshot's attack, multiplied by 1/14 in Divine Beast Cave and up to 1/2 in Demon Shaft. It has the element of the shot, and can freeze, poison or slow as the shot does.<br>The copy is also a shield, and monsters swing at it, not at her. The fifth swing breaks it. The action gauge shows its health. After it breaks, the gauge fills again in 4 seconds. The copy only appears with a full gauge.<br>**Guardian Grace**: Same as the Angel Shooter, but it heals each half second.<br>**Spirit Beast**: Same as the Divine Beast Title, but the cat has Dran's wings, is gold and is 1.2 times the size.<br>**Heal**: This slingshot always has the Heal ability. In Xiao's hand, each heal also gives 1 HP to the other party members. | The lock-on distance, the speed and the cat, which has the cape and mask. Guardian Reflector uses Super Steve's own model as the shield. Guardian Grace also heals the party if the sphere has the Heal ability. |

#### Goro

| Weapon | Ability | On Super Steve |
|---|---|---|
| Mallet | — | — |
| Steel Hammer | **Big Hammer**: Hold the guard, and the hammer grows to 1.3 times its size in 2 seconds. If you release the guard too early, it becomes small again. The full size lasts for 15 seconds. Hold the guard again to make it grow again. The swings, the attack, and the size and reach of the charge attack's impact increase with the size. Hammers that you build up from this one also have this ability. | Each pellet is the head of the Steel Hammer, at 3/4 of its size and half the usual speed. Its range does not change. It throws the monster back, as with the Baselard. |
| Magical Hammer | **Big Hammer**: Same as the Steel Hammer, up to 1.4 times the size.<br>**Circle Amplifier**: Same as the Crysknife.<br>**Bait Ward**: When you own this hammer, fish that do not take your bait turn away from the hook every 5 seconds. Matataki's waterfall and East Harbor do not turn them back to you. Fish that like the bait a little do not turn away.<br>**Channel Elements**: Each hit has all 5 elements and all their effects. You cannot select one element. The damage after defense uses the monster's weakest resistance. Each element then adds damage × (0.5% of Magic + 0.4% of its points), changed by the monster's resistance to that element. An element that the monster is immune to adds nothing. A monster that is immune to all 5 takes no damage. A weapon built up from this hammer starts with no selected element. | Channel Elements for Xiao's shots. |
| Battle Ax | **Woodcutter**: With this ax in hand, hits on plants do 2 times the damage. A plant that you kill gives 2 times its ABS. | Woodcutter. |
| Turtle Shell | **Hard Shell**: This hammer loses half the usual WHP. Durable and Fragile still apply. With it equipped, Goro has 5 more defense, in addition to the defense from food. The menus show it. | Super Steve loses half the usual WHP, and Xiao has 5 more defense. |
| Big Bucks Hammer | **Midas Touch**: This hammer curses Goro while it is equipped. While he is cursed, his hits can change a monster into a gold statue, but not a boss. This occurs when the hit kills the monster or when its life is less than a quarter.<br>The statue stays until the floor ends, and you cannot walk through it. It counts as a kill and gives ABS. It drops a Gold Bullion 1 time in 10, but never in place of a key. A drop inside the statue slides out when you stand against it. A weapon swing at a statue throws you back.<br>Goro becomes gold if you remove the curse with an item, or if a hit would knock him out (he keeps 1 HP). He cannot move until an item heals the freeze. Attacks and ailments do not hurt him, and a monster that hits him is thrown back. The curse comes back on the next floor. | Midas Touch for Xiao: the sphere curses her, her shots change monsters into gold, and she becomes gold as Goro does. Shots and Goro's thrown items stop at a statue. |
| Frozen Tuna | **Cold Storage**: Each point of WHP that this hammer loses goes into a pool as 1 HP. The pool heals Goro 1 HP each half second until he has full HP, and keeps the remaining HP. A repair or a change of weapon empties the pool.<br>**Freeze**: Each hit has a 1 in 20 chance to freeze all monsters near enough to move for 5 seconds. It also freezes Goro for 3 seconds. Blizzards, Sams and Ice Gemrons do not freeze. Each frozen body is in an ice prison of its size. A hit on Goro stops his freeze. | Xiao has her own pool and the same chance to freeze monsters and herself. |
| Gaia Hammer | **Big Hammer**: Same as the Steel Hammer, up to 1.5 times the size.<br>**Tremor**: Where the smash lands, the burst of light from a Golem's fists occurs. The shockwave reaches 20 units, not 15. A usual swing also makes a burst and a shockwave where the hammer hits the ground. It reaches 15 units and does the damage of the swing. The shockwaves hit all monsters in reach, at no cost in WHP, and throw them back approximately 17 units from where the hammer lands. The last, overhead swing of the smash throws monsters the same distance. The bursts and the shockwaves grow with the hammer, up to 1.5 times. The screen shakes more, and the controller vibrates lightly. | **Tremor** for Xiao: Hold a shot for 1 second. When you release it, she fires the white ball of an Earth Digger. The ball goes where Xiao aims and falls as it flies. A level shot comes down approximately 90 units away. Where it hits the ground or a monster, the burst of light and the shockwave of the smash occur. The shockwave reaches 20 units. It does the damage of the shot to all monsters in reach and throws them back approximately 17 units. A ball that hits a wall makes no shockwave. This shot costs 2 times the WHP. |
| Last Judgement | **Big Hammer**: Same as the Steel Hammer, up to 1.5 times the size.<br>**Condemnation**: Each hit does more damage to a type of monster that hurt Goro on this floor. The extra damage is the total that this type did to him, before his defense. For example, if Skeleton Soldiers did 80 damage, each hit on a Skeleton Soldier does 80 more. Hits that he blocks do not count. The total goes back to zero on each new floor. A floor and its back floor have the same total.<br>Undead monsters that you kill do not get up again. You can lock on from 2 times as far. | Condemnation with the damage that Xiao took, the lock-on distance, and undead monsters that stay down. |
| Tall Hammer | **Colossus**: Hold a full charge, and Goro and the hammer grow up to 2 times his height in 5 seconds. When you release it, he keeps his size. A new charge makes him grow more.<br>After 30 seconds from the start of the growth, he shrinks to half his height in 2 seconds and cannot grow. After 12 seconds from the start of the shrink, a turquoise explosion brings him back to his usual size.<br>His size multiplies his attack, his reach, how far he throws monsters, and the area where monsters can hit him. His defense changes by up to +15 at 2 times his height and by -15 at half his height.<br>**At 2 times his height**: A monster that he walks into takes a quarter of a hammer hit each half second, at no cost in WHP. Hits on him are one level lighter. A guard-break becomes a knockback, and a knockback becomes a light hit. He blocks a light hit and does not stop his action. One attack can hit him only one time.<br>**At 1.5 times his height or more**: A hammer switch operates when he steps on it.<br>His sounds become lower when he is big and higher when he is small. The camera moves away and up with his size. His colours change with his size. | **Colossus** for Xiao: continue to hold a drawn shot after it is ready. The times and effects are the same as for Goro. Her size also changes the damage and size of her pellets.<br>At 2 times her height, she jumps Osmond's gaps in one leap. Below her usual size, she cannot jump her own gaps, and the game shows "Even Xiao can't jump this distance." |
| Satan's Ax | **Pull of the Underworld**: When Goro releases a full charge, he pulls all monsters within 100 units until the smash hits the ground. While he holds the charge, he pulls a quarter as strongly. The pull is much stronger near him: gentle at 40 units and strong at 10. Walls stop the monsters. Heavy monsters move less, and monsters that hits cannot move (Opar, the plants, the bosses) do not move. Pink sparks and a pink red fireball around Goro show the pull. | Hold a shot for 1 second to fire a pink red fireball. It flies at half the speed of a pellet for 2 times as long. It pulls monsters half as strongly as Goro's smash. It goes through monsters and hits each one time, and then pulls that monster 3 times as strongly. Where the shot ends, a blast hits all monsters within 14 units for the damage of the shot. All other pellets are the pink pellets of the Flamingo. |
| Plate Hammer | **Big Hammer**: Same as the Steel Hammer, up to 1.3 times the size.<br>**Tempering**: Each time this hammer breaks and Auto Repair Powder repairs it, its maximum WHP increases by 1, up to 99. | Tempering for Super Steve's maximum WHP. |
| Trial Hammer | — | — |
| Inferno | **Big Hammer**: Same as the Steel Hammer, up to 1.5 times the size. The blast and the shockwave of the smash grow with the hammer.<br>**Pull of the Underworld**: Same as Satan's Ax.<br>**Fire charge**: The charge attack always has the fire element. Other swings use the selected element. Where the smash lands, Mr. Blare's blast occurs at 1.5 times its size. The shockwave reaches 20 units, not 15.<br>**Fireproof**: With this hammer in hand, monsters' fire attacks do not hit Goro.<br>**Condemnation**: Same as Last Judgement. Burning Aura does not get the extra damage.<br>**Burning Aura**: Each second of the pull, each monster in it loses 1% of its maximum HP. Attack and defense do not change this. A guard does not stop it. A monster that is immune to fire takes no damage. A monster farther than 30 units is afraid and moves back, if its kind can, until the pull brings it within 30 units. The room becomes red during the pull. | Xiao is fireproof and has Condemnation, as with the sphere of Last Judgement. While she holds a drawn shot, she pulls monsters a quarter as strongly as the pellet, with Burning Aura. A charged shot is the pull pellet of Satan's Ax with the fire element and Burning Aura. Where it ends, a blast hits within 20 units for the damage of the pellet, with the fire element. |

#### Ruby

| Weapon | Ability | On Super Steve |
|---|---|---|
| Gold Ring | — | — |
| Bandit's Ring | **Double Take**: With this ring in hand, Ruby can steal the same item again from a monster that already lost it to any weapon. The usual chance applies (1 hit in 10), and the bag must have space. You cannot steal from a monster more than 2 times. | Double Take for Xiao's shots. The sphere of this ring has its Steal ability. |
| Crystal Ring | **Curse**: With this ring equipped, Ruby is cursed again on each floor. While she is cursed, she can select only the Ice element. All her orbs become the ice arrows of the Crystal Gemron, at the damage of the orb. The arrow of a charged orb is 1/4 faster. Arrows turn 90 degrees each second toward the monster that she is locked on to. With no lock-on, they go to the nearest monster, or to the nearest door crystal.<br>**Prism**: The arrows open door crystals of all colours.<br>Holy water removes the curse without a penalty. Ruby then has her own orbs and all elements until the next floor, or until she changes weapon. | — |
| Platinum Ring | — | — |
| Goddess Ring | — | — |
| Fairy's Ring | **Fairy Fortune**: When you own this ring, each fish that you catch gives 2 times the fishing points. The catch message shows these points in red with a picture of the ring. The Garayans (Mardan and Baron) give their usual points. | — |
| Destruction Ring | — | — |
| Satan's Ring | — | — |
| Athena's Armlet | — | — |
| Mobius Ring | — | — |
| Pocklekul | **Pockle Call**: With this ring in hand, hold guard for 1 second to call a pockle. It is one of the 7 day pockles or Hell Pockle, at random, and a notice tells you its name.<br>The pockle has its own life and fights for Ruby. It attacks the monster that she is locked on to, or the nearest one. With no monster near, it follows her. Ruby gets its kills and their ABS. Its steal swings take gold, which it drops when it falls. Monsters that it touches attack it, and it cannot hurt Ruby.<br>Only 1 pockle can be there at a time. It leaves when it falls, when Ruby is far from it, when you change the weapon or member, and when the floor ends. | The same pockle from Xiao's guard. |
| Thorn Armlet | **Thorn Guard**: While Ruby guards, a giant copy of the armlet turns around her waist. A monster's melee attack does not hurt her, also if it can break a guard. The monster takes the damage of its own attack and is thrown back as far as with the Baselard. This hit uses the abilities of the armlet and costs no WHP. The thorns do not stop shots, but her guard does.<br>The speed bar shows the health of the thorns, and they only appear with a full bar. Each blow takes a third of the bar, and the third blow breaks the thorns. They come back after you release the guard and the bar fills again. | Thorn Guard for Xiao. Her thorns are 5 Pricklys around her waist. |
| Secret Armlet | **Favoured Circles**: When you own this armlet, all bad magic circles are good. The money-loss circle gives money, the max-WHP-loss circle increases the maximum WHP, and the WHP-loss circle restores the WHP. The stat-loss circle increases its stat, element and anti by the same quantity, up to 99. The circle that enrages monsters makes all monsters on the floor half as fast for 5 seconds. Circle Amplifier also applies to these circles, and the slow then lasts 10 or 15 seconds. | — |

#### Ungaga

| Weapon | Ability | On Super Steve |
|---|---|---|
| Fighting Stick | — | — |
| Javelin | **Marine Hunter**: With the Javelin in hand, marine monsters (those of Sea Killer) have no defense, and their hardness adds no wear to the weapon. A marine monster that you kill gives 2 times its ABS. | Marine Hunter. |
| Halberd | **Tornado Charge Buff**: The shot of Ungaga's charge flies 1.4 times as fast, and thus farther. It is 1.1 times as large, and its hit is also wider. | Hold a shot for 0.5 seconds to charge it. It flies 1.4 times as fast, is 1.1 times as large and does 1.5 times the damage. It costs 2 times the WHP. |
| DeSanga | **Vampire**: Each monster that Ungaga kills with this spear restores 5 WHP to it, up to its maximum. | Vampire for Xiao's kills. |
| Scorpion | **Tornado Charge Buff**: Same as the Halberd, at 1.7 times the speed and 1.3 times the size.<br>**Venom**: When a monster gets poison while Ungaga has this spear in hand, his own poison goes away. The weapon also gets half the ABS of that monster, up to its maximum. A monster that already has poison does not count again.<br>**Venom Lure**: When you own this spear, fish see the Poisonous Apple on the hook from 2 times as far. This includes the distance from the Flamingo's Bait Flamboyance. | The charged shot of the Halberd, at 1.7 times the speed and 1.3 times the size. Venom for Xiao and Super Steve. |
| Partisan | **Quick Combo**: With this spear in hand, Ungaga's 3 combo swings are 4/3 as fast. His charge does not change. | Swift Strikes (see the Shamshir): the draw is 1.6 times as fast, and the shot fires sooner. |
| Mirage | **Tornado Charge Buff**: Same as the Halberd, at 2 times the speed and 1.5 times the size.<br>**Lock-on**: You can lock on from 2 times as far.<br>**Decoy**: Hold guard for 0.25 seconds, and Ungaga leaves a copy of himself. For 12 seconds, all monsters attack the copy, not him. A monster that he hits attacks him again. Confused monsters also attack the copy.<br>Hold guard again to put a new decoy where he stands. The old one goes away, and all monsters attack the new one, also those that he hit. | The charged shot of the Halberd, at 2 times the speed and 1.5 times the size. Xiao's own decoy and the lock-on distance. |
| Terra Sword | **Tornado Charge Buff**: Same as the Halberd, at 2.5 times the speed and 1.7 times the size.<br>**Lock-on**: You can lock on from 2 times as far.<br>**Big Rock**: Hold guard for 5 seconds while you are locked on, and Master Utan's boulder falls on that monster. It lands approximately 2.5 seconds later. All monsters within 26 units take 4 times the attack, and a guard does not stop it. They are thrown back 2 times as far as with Big Bang's blast. It costs 10 WHP.<br>The boulder then stays for 20 seconds as a solid rock. It stops monsters, their shots and Ungaga. It hits a monster below it for the attack each second. You cannot charge again while it is there. | The charged shot of the Halberd, at 2.5 times the speed and 1.7 times the size, and the lock-on distance.<br>Big Rock drops a nut on the monster's head for half the attack, and a guard does not stop it. The nut then stays near for 20 seconds, and the monster is confused for that time. A monster that is already confused keeps its own confusion. |
| Hercules' Wrath | **Tornado Charge Buff**: Same as the Halberd, at 2.5 times the speed and 1.7 times the size.<br>**Lock-on** and **Decoy**: Same as the Mirage, but the decoy stays for 18 seconds.<br>**Air Strike**: After the decoy appears, continue to hold guard for 5 seconds. The room becomes dark and the spear becomes gold. The charge stays as long as a decoy is there. Ungaga's next swing calls a blast on the decoy. Monsters within 20, 50, 80 or 100 units take 4, 3, 2 or 1 times the attack and are thrown back. A guard does not stop the blast. The strike uses up the decoy and costs 20 WHP. | The charged shot of the Halberd, at 2.5 times the speed and 1.7 times the size. Xiao's own decoy and the lock-on distance. Air Strike charges in the same way. The blast occurs where Xiao's next pellet ends. |
| Babel's Spear | **Tornado Charge Buff**: Same as the Halberd, at 2.5 times the speed and 1.7 times the size.<br>**Lock-on**: You can lock on from 2 times as far.<br>**Curse of Babel**: With this spear in hand, hold guard for 5 seconds. A giant copy of the spear rises from the floor below the monster that Ungaga is locked on to. With no lock-on, it rises below the nearest monster in reach, or in front of him. Its tip hits the monster for the attack and throws it back, as with the Baselard.<br>The spear stays for 20 seconds as a solid pillar. It stops monsters, their shots and Ungaga. Each 0.25 seconds, it hits each monster that touches it for 1/6 of the attack and pushes it. These hits cost no WHP.<br>While the spear is there, all monsters on the floor except bosses are confused. No hit can make their confusion longer. The confusion stops when the spear goes away. If you change the weapon or member, the spear goes away immediately. Only 1 spear can be there at a time.<br>Confused monsters walk to the monster that they attack and fight it. | The charged shot of the Halberd, at 2.5 times the speed and 1.7 times the size, and the lock-on distance.<br>Curse of Babel raises a statue of Super Steve with the same first hit and confusion. Its hands hit the monsters in reach each 0.75 seconds for half the attack. |
| 5 Foot Nail | — | — |
| Cactus | **Tornado Charge Buff**: Same as the Halberd, at 2 times the speed and 1.5 times the size.<br>**Absorb**: Each hit restores Ungaga's thirst by a tenth of its damage (100 damage is 1 drop). Rock, metal and undead monsters give nothing.<br>**Desert Bloom**: Hold guard for 0.25 seconds to raise a giant cactus in front of him. It stays for 10 seconds as a solid pillar. It stops monsters, their shots and Ungaga. Each 0.25 seconds, it hits each monster that touches it for 1/6 of the attack and pushes it. These hits cost no WHP. Hold guard again to move the cactus. | The charged shot of the Halberd, at 2 times the speed and 1.5 times the size. Absorb for Xiao's thirst. Desert Bloom raises the two trees of Queens, which stop monsters but do not hurt them. |

#### Osmond

| Weapon | Ability | On Super Steve |
|---|---|---|
| Machine Gun | — | **Moving while firing**: Xiao can walk while she draws, holds and releases a shot, as Osmond does. She continues to look where she aims.<br>**Rapid Fire**: Hold X, and Xiao continues to fire, in third person or first person. After the first draw, she fires a pellet each 18 frames (approximately 3 each second). Each pellet is an ordinary shot with full damage and usual wear. She does not wait for the action gauge. Release X to stop. A short press fires one ordinary shot. |
| Jackal | **Predator**: With the Jackal in hand, hits on beasts do 2 times the damage. A beast that you kill gives 2 times its ABS. | Moving while firing and Rapid Fire, same as the Machine Gun. Predator for Xiao's hits. |
| Blessing Gun | **Blessed Bait**: When you own this gun, only a fight uses up the bait. The bait stays on the hook when the float sinks or a hooked fish gets away.<br>**Blessing Boost**: Each element stat that an attachment increases gets 1 more point on this gun. All attachments count: Fire to Holy, gems and SynthSpheres. The point applies to stats, damage, build-ups and level-ups. | Blessing Boost for Super Steve's own attachments while he has the sphere. Moving while firing, same as the Machine Gun.<br>**Flamethrower**: While Xiao holds a drawn shot, Osmond's flame (46 units) burns from her slingshot. When you release the shot, her pellet fires. The flame uses Super Steve's attack and element, and wears him as it wears Osmond's gun. Xiao gets its kills and ABS.<br>The flame uses a full action gauge in 200 frames. If the gauge becomes empty, the flame stops and no pellet fires. The gauge then fills at Osmond's slower rate before she can shoot again. |
| Skunk | **Longer Flame**: With the Skunk in hand, the flame is 2 times as long and as wide. It reaches 92 units, not 46. The flame of the Blessing Gun does not change. | Moving while firing, same as the Machine Gun. The flamethrower of the Blessing Gun, with the longer flame of the Skunk (92 units, 2 times as wide). |
| G Crusher | **Stopping Power**: Same as the Swallow.<br>**Guard Crusher**: A hit that a monster's guard would stop has a 1 in 10 chance to go through it. The monster still raises its guard.<br>**Giant Crusher**: Hits on heavy monsters do more damage. A monster that hits cannot move (the bosses, the Opar) takes 2 times the damage. A Golem, Titan or Dragon takes 1.5 times, and a Rockanoff takes 1.2 times. Plants are not heavy. | Moving while firing and Rapid Fire, same as the Machine Gun. Stopping Power, Guard Crusher and Giant Crusher for Xiao. |
| Hexa Blaster | — | Moving while firing, same as the Machine Gun. |
| Star Breaker | **Shooting Stars**: Each hit, blocked or not, has a 1 in 1000 chance to send a shooting star. The star falls to the floor 15 to 150 units in front of Osmond, where he can walk to it. It is an empty SynthSphere, and only its sparkle shows. A message tells you that it came. Walk to it to pick it up. It stays there if your attachment bag is full, and goes away when the floor ends.<br>**Stopping Power**: Same as the Swallow.<br>**Guard Crusher**: Same as the G Crusher. | Moving while firing and Rapid Fire, same as the Machine Gun. Shooting Stars at a 1 in 200 chance for each of Xiao's hits, blocked or not. Stopping Power and Guard Crusher for Xiao. |
| Supernova | — | Moving while firing, same as the Machine Gun. |
| Snail | **Slime Trail**: Each hit has a 1 in 20 chance to goo the monster, which makes it half as fast. It has no effect on a monster that is immune to ailments, or that is already frozen, poisoned or angry. | Moving while firing, same as the Machine Gun. Slime Trail for Xiao's pellets. |
| Swallow | **Wing Clipper**: With the Swallow in hand, hits on flying monsters do 2 times the damage. A flying monster that you kill gives 2 times its ABS. Flying monsters are the sky family: Hornets, Phantoms, Cave Bats, Evil Bats and Crescent Barons.<br>**Stopping Power**: Each hit throws the monster back approximately 1.7 units, a tenth as far as with the Baselard. Heavy monsters move less. | Moving while firing and Rapid Fire, same as the Machine Gun. Wing Clipper and Stopping Power for Xiao. |

### Weapon stats

| Weapon | Ability | WHP | AT | ED | SP | MP | Elements | Anti | Slots |
|---|---|---|---|---|---|---|---|---|---|
| Macho Sword | Abs Up (always) |  |  |  |  |  |  |  |  |
| Heaven's Cloud |  |  | max 102 → 180 |  |  | max 85 → 180 |  |  | 2 → 3 |
| Lamb's Sword¹ |  |  |  |  |  |  |  |  | 2 → 3 |
| Brave Ark |  |  |  |  |  |  |  |  | 2 → 3 |
| Evilcise | Poor (always) |  |  |  |  |  |  |  |  |
| Sand Breaker |  |  |  |  |  |  |  |  | 2 → 3 |
| Choora |  |  |  |  |  |  |  |  | 2 → 3 |
| 7 Branch Sword |  | 30 → 47 | 65 → 67 | 40 → 47 | 80 → 77 | 35 → 37 | All 20 → 17 | All 0 → 7 |  |
| Chronicle 2 |  |  | max 350 → 999 |  |  |  |  |  |  |
| Bone Slingshot | Fragile (50% chance) |  |  |  |  |  |  |  |  |
| Hardshooter | Fragile (50% chance) |  |  |  |  |  |  |  |  |
| Matador | Critical (always) |  |  |  |  |  |  |  |  |
| Angel Gear | Heal (always) |  |  |  |  |  |  |  |  |
| Frozen Tuna | Stop (always) |  | max 56 → 100 |  |  | max 30 → 678 |  |  | 2 → 3 |
| Crystal Ring |  |  |  |  |  |  | Holy 20 → 0, Ice 0 → 20 |  |  |
| Platinum Ring |  |  |  |  |  |  | Ice 20 → 0, Holy 0 → 20 |  |  |
| Goddess Ring | Heal (always) |  |  |  |  |  |  |  |  |
| Destruction Ring |  |  | 50 → 60 |  |  | max 99 → 140 |  | Metal Breaker 30 → 40 |  |
| Athena's Armlet | Abs Up (always) |  |  |  |  |  |  |  |  |
| Pocklekul |  |  | 35 → 28 |  |  | 55 → 28 |  |  |  |
| Thorn Armlet |  |  | max 60 → 70 |  |  | max 46 → 65 |  | Stone Breaker 0 → 20, Beast Buster 0 → 20 |  |
| DeSanga | Drain (always) |  |  |  |  |  |  |  |  |
| Babel's Spear | Confuse |  |  |  |  |  |  |  | 3 → 4 |
| Blessing Gun |  |  | max 56 → 87 |  |  | max 30 → 80 |  |  |  |
| Skunk |  |  | max 72 → 143 |  |  | max 55 → 105 |  |  |  |

¹ Lamb's Sword also transforms and gets its power boost at 50% WHP, not 20%.

### Buildup paths

These are the changes to the build-up paths of weapons. ★ identifies a final form.

#### Toan

> **Mod changes:** Choora builds up only to Maneater, not to Heaven's Cloud. Heaven's Cloud is a final form and does not build up to Dark Cloud.

```
Baselard
  ├─ Sax ─────┐
  └─ Shamshir ─┴─ Dusack ─┬─ Brave Ark → Dark Cloud → 7th Heaven ★
                           └─ 7 Branch Sword → Atlamillia Sword → Chronicle Sword ★

Gladius
  ├─ Small Sword → Tsukikage → Heaven's Cloud ★
  └─ Chopper ─┬─ Choora → Maneater → Atlamillia Sword → Chronicle Sword ★
               └─ Dusack ─┬─ Brave Ark → Dark Cloud → 7th Heaven ★
                           └─ 7 Branch Sword → Atlamillia Sword → Chronicle Sword ★

Crysknife
  ├─ Small Sword → Tsukikage → Heaven's Cloud ★
  └─ Sandbreaker → Antique Sword → Brave Ark → Dark Cloud → 7th Heaven ★

Buster Sword → Claymore → Cross Hinder → Big Bang → Sword of Zeus ★

Wise Owl Sword → Lamb's Sword → Atlamillia Sword → Chronicle Sword ★

Bone Rapier → Evilcise → Drainseeker → Dark Cloud → 7th Heaven ★

Kitchen Knife
  ├─ Sax ─────────────────┐
  └─ Chopper ─┬─ Choora → Maneater → Atlamillia Sword → Chronicle Sword ★
               └──────────┴─ Dusack ─┬─ Brave Ark → Dark Cloud → 7th Heaven ★
                                      └─ 7 Branch Sword → Atlamillia Sword → Chronicle Sword ★

Sun Sword → Big Bang → Sword of Zeus ★

Macho Sword
  ├─ Aga's Sword → Atlamillia Sword → Chronicle Sword ★
  └─ Cross Hinder → Big Bang → Sword of Zeus ★

Serpent Sword
  ├─ Tsukikage → Heaven's Cloud ★
  └─ Evilcise → Drainseeker → Dark Cloud → 7th Heaven ★

Mardan Eins → Mardan Twei → Arise Mardan ★

Chronicle 2 ★
```

#### Xiao

> **Mod changes:** Hardshooter builds up only to Double Impact, not to Matador. Double Impact builds up only to Matador (before: Divine Beast Title). Thus, all Steel and Bandit paths go through Matador before Divine Beast Title.

```
Steel Slingshot → Hardshooter → Double Impact → Matador → Divine Beast Title → Angel Shooter → Angel Gear ★

Bone Slingshot → Flamingo → Dragon's Y → Divine Beast Title → Angel Shooter → Angel Gear ★

Bandit Slingshot ─┬─ Hardshooter → Double Impact → Matador → Divine Beast Title → Angel Shooter → Angel Gear ★
                  └─ Double Impact → Matador → Divine Beast Title → Angel Shooter → Angel Gear ★

Steve → Super Steve ★
```

#### Goro

> **Mod changes:** Big Bucks Hammer builds up only to Magical Hammer, not directly to Gaia Hammer. Frozen Tuna is a final form and does not build up to Turtle Shell. Last Judgement builds up only to Inferno (before: Tall Hammer).

```
Steel Hammer → Plate Hammer → Magical Hammer ─┬─ Gaia Hammer → Tall Hammer ★
                                               └─ Last Judgement → Inferno ★

Trial Hammer → Gaia Hammer → Tall Hammer ★

Big Bucks Hammer → Magical Hammer ─┬─ Gaia Hammer → Tall Hammer ★
                                    └─ Last Judgement → Inferno ★

Turtle Shell ─┬─ Magical Hammer ─┬─ Gaia Hammer → Tall Hammer ★
              │                   └─ Last Judgement → Inferno ★
              └─ Battle Axe → Satan's Axe → Inferno ★

Battle Axe → Satan's Axe → Inferno ★

Frozen Tuna ★
```

#### Ruby

> **Mod changes:** Platinum Ring builds up to Crystal Ring or Thorn Armlet (before: Crystal Ring or Fairy Ring). Thorn Armlet builds up only to Destruction Ring (before: Platinum Ring). Pocklekul builds up to Fairy Ring, Goddess Ring or Satan's Ring (before: Fairy Ring).

```
Platinum Ring ─┬─ Crystal Ring ─┬─ Goddess Ring → Athena's Armlet → Secret Armlet ★
               │                └─ Satan's Ring → Mobius Ring ★
               └─ Thorn Armlet → Destruction Ring → Mobius Ring ★

Bandit's Ring ─┬─ Crystal Ring ─┬─ Goddess Ring → Athena's Armlet → Secret Armlet ★
               │                └─ Satan's Ring → Mobius Ring ★
               └─ Pocklekul ─┬─ Fairy Ring → Destruction Ring → Mobius Ring ★
                             ├─ Goddess Ring → Athena's Armlet → Secret Armlet ★
                             └─ Satan's Ring → Mobius Ring ★
```

#### Ungaga

```
Javelin ─┬─ Desanga ─┐
          └─ Partisan ┴─ Cactus → Terra Sword → Babel Spear ★

Halberd → Scorpion ─┬─ Mirage ─┬─ Terra Sword → Babel Spear ★
                    │           └─ Hercules' Wrath ★
                    └─ Cactus → Terra Sword → Babel Spear ★

5 Foot Nail ─┬─ Scorpion ─┬─ Mirage ─┬─ Terra Sword → Babel Spear ★
             │             │           └─ Hercules' Wrath ★
             │             └─ Cactus → Terra Sword → Babel Spear ★
             └─ Partisan → Cactus → Terra Sword → Babel Spear ★
```

#### Osmond

> **Mod changes:** Skunk is a final form and does not build up to Hexa Blaster. Jackal and Snail do not build up to Blessing Gun. Blessing Gun is a starting weapon with its own path.

```
Jackal → Swallow → G Crusher → Star Breaker ★

Snail → Hexa Blaster → Supernova ★

Blessing Gun → Skunk ★
```

## Enemies

- All monsters near enough to see now attack, not only the 4 nearest. Before, the other monsters stood still and no hit could touch them.
- The strength of a monster outside its home dungeon (or Demon Shaft band) agrees with the monsters of that dungeon.
  - The life, ABS, defense and damage of a monster from earlier in the game increase to the average there.
  - Those of a monster from later in the game decrease to the strongest that you met before.
  - Similar monsters, such as Cave Bat and Evil Bat, keep their order of strength.
  - Bosses and mimics do not change.
- Stronger Enemies option (Options, Expanded page): each monster has the life, defense and damage of one region deeper. This also applies after the last Demon Shaft floors.
  - No monster becomes weaker.
  - A mimic is at least as strong as the next mimic.
  - ABS does not change.
- Randomize Enemies option (Options, Expanded page): each time you enter a dungeon, its floors and back floors get random monsters from the full game.
  - Boss and event floors do not change.
  - A floor usually gets 5 to 9 kinds, but sometimes only a few. The mimic and king mimic of the dungeon are often there too.
  - A floor keeps its monsters until you leave the dungeon.
- With Randomize Enemies on, half of the floors have a themed group.
  - Examples are cards, days of the week, dragons, pirates, undead, an element or a Demon Shaft band.
  - The group fills the floor, or each of its monsters appears one time with other kinds. These are the mimics of the dungeon, usually with some of its own monsters.
  - Demon Shaft bands occur most often in Demon Shaft.
- Minotaur Joe can appear on regular floors. He fights where the floor puts him, with his own sounds but no crowd. When you defeat him, he falls, fades away and gives ABS. There is no defeat scene.
- Master Utan can appear on regular floors. He fights on the ground of the floor, with his own sounds. When you defeat him, he falls, fades away and gives ABS. There is no defeat scene.
- The Ice Queen can appear on regular floors after Ruby joins the party.
  - She fights where the floor puts her, with her barrier and her own sounds.
  - Her arrows, ice prison, meteors, blasts and tornadoes do not use the monster places of the floor.
  - Her ice arrows are slower and freeze only sometimes. The Anti-Freeze Amulet protects you.
  - Her barrier does not count as a kill.
  - When you defeat her, she falls, fades away and gives ABS. There is no defeat scene.
- King's Curse can appear on regular floors after Ungaga joins the party. He fights where the floor puts him, with his black smoke and his own sounds. When you defeat his coffin, it falls, fades away and gives ABS. There is no defeat scene.
- The Black Knight can appear on regular floors, on his mount or on foot. If the mount falls, he continues to fight on foot. When you defeat him, a light comes down on him, and he fades away and gives ABS. There is no defeat scene.
- Dran can appear on regular floors. His arena is the largest room of the floor, and he has his own sounds. When you defeat him, he falls, fades away and gives ABS. There is no defeat scene.
- The strength of a boss on a regular floor agrees with the dungeon. Its life, ABS and damage are set for each dungeon and for each 20 floors of Demon Shaft. The Black Knight gives 110 ABS.
- Randomizer Bosses option (Off, Defeated or Any): a randomized floor can have a boss. The boss comes with its own group of monsters and the mimics of the dungeon. "Defeated" uses only the bosses that you defeated.
- New monster on randomized floors: the Bomb Gemron, a black Gemron with bombs.
  - It is weak to fire and immune to all other elements.
  - It throws bombs and explodes when it dies.
  - When it has little life left and you are near, it lights its fuse and destroys itself.
- New monster on randomized floors: the Crystal Gemron, a pale blue Gemron with crystal balls.
  - It is weak to ice and immune to all other elements.
  - It fires the Ice Queen's homing ice arrow, which can freeze you. While you are frozen, it puts you in her ice prison.
- New monster on randomized floors: the Atla Gemron, a deep blue Gemron that holds an atla.
  - It is weak to wind and immune to all other elements.
  - It fires the burst of the Atlamillia straight ahead, and the burst grows as it flies.
  - When it dies, the atla stays on the floor for you to pick up.
  - The atla gives an Atlamillia Sword (from Sun & Moon Temple on) or a SynthSphere. The sphere is from the Atlamillia Sword, the dungeon's featured weapon or a different weapon.
- The Bomb, Crystal and Atla Gemrons have their own miniboss loot.
  - Bomb Gemron: Big Bang (from Gallery of Time) or Auto Repair Powder.
  - Crystal Gemron: the Crystal Ring (boosted from Shipwreck) or Powerup Powder.
  - Atla Gemron: the Atlamillia Sword (from Shipwreck) or a Turquoise.
- Poison on enemies lasts for 30 seconds. The damage of each tick changes with the resistance of the monster.
- Faster Enemies option (Options, Expanded page): monsters move and act 2 times as fast. Each attack goes back to its usual speed for the time when it can hit.
- Harder Enemy AI option (Options, Expanded page): defeated monsters can get up again.
  - Monsters with a get-up animation do this approximately 30% of the time, with part of their life. Examples are the Skeleton Soldier, the Days of the Week and the card soldiers.
  - The undead that always could do this (Mummy, Master Jacket, Gacious, Horn Head, Silver Gear) do it approximately 45% of the time.
- Minibosses: most floors and back floors have a miniboss.
  - It is most often a monster of the most common kind on the floor. A second miniboss is rare, and is never of the same kind.
  - It is 1.5 times as large, with 3 times the life and ABS, 4 times the money, and 1.5 times the defense and damage.
  - It has a longer reach. It sees you and attacks from farther away.
  - Thrown items do a tenth of their damage to it.
  - It always drops something.
  - If you leave it alive, it is still there when you come back between the floor and its back floor. If you defeat it, it does not come back.
- Miniboss loot: a miniboss drops an item, not money.
  - The item comes from [the loot of its kind](expanded/docs/miniboss-loot.md): its rare drop 5% of the time and its common drop 30% of the time.
  - An item marked with a dungeon drops from that dungeon on. In a later dungeon, a better item replaces some items (→).
  - If it drops none of these, it drops the key to the back floor 35% of the time. If not, it drops a weapon of the dungeon, a gem, an attachment, a powder, a Stamina Drink or a Dran's Feather.
  - Weapons marked ★ are boosted. When you pick them up, they have the stats in that list.

## Towns

- You can play as each ally in town. Select them in the party menu, with the change sequence of the dungeon. They have full walk animations.
- The character that you select stays the one that you play.
  - This applies between towns (also Yellow Drops and the Moon Factory), into and out of dungeons, and after you load the save.
  - A cutscene changes the character to Toan, and he then stays the one that you play.
  - A dungeon floor that limits who can fight still selects the character there.
- When you talk as an ally, the people of the towns use the name of that ally, not the name of Toan. Lines about Toan do not change.
- Each ally uses ladders in a different way. Xiao leaps, Goro hops, Ruby floats and Osmond flies. Ungaga refuses.
- When Xiao stands still in town, her cat sits. It gets up when she moves.
- All allies can go into the submarine at East Harbor. Xiao, Goro and Osmond leap in, as they do down ladders. Ruby and Ungaga jump in as Toan does.
- An ally who uses the submarine stays the character for the trip. At the Sunken Ship and at East Harbor, they come out of the hatch in their own way. Xiao leaps, Goro hops, Ruby floats, Osmond flies and Ungaga jumps.

## Fishing

- Matataki waterfall has the Niler, not the Gummy. East Harbor has the Gobbler, not the Piccoly.
- Negies live only at Yellow Drops. If Devia already asked you for Negies at Muska Lacka, Dens count for that quest.
- The normal fish at Muska Lacka are Gobblers (30%), Dens, Heelas and Pupfish (10%).
  - In the afternoon, Heelas are 40% and Dens are 20%.
  - At night, Dens are 40% and Heelas are 20%.
  - In the morning and at dusk, Dens and Heelas are 30% each.
- The fishing prize exchange has the Flamingo for 1000 FP, not the Matador.
- At East Harbor, a cast from the sign stays in the water. Before, it landed just past the edge of the fishing area, and Toan reeled it in immediately.
- New fish: the Manbo, an ocean sunfish with tall fins, a dark back and a pale belly.
  - It lives at East Harbor, and only comes in the afternoon. Each fish there then has a 1 in 20 chance to be a Manbo.
  - It is usually near 100 cm long, the same as the Baron Garayan. It can be from 50 cm to 300 cm, and gives 25 to 100 fishing points.
  - Its favourite bait is the Gooey Peach. It also takes the Evy, but not often. It takes no other bait.
  - The Mardan swords can call it with Fish Summon after you catch one. It lies on its side and drifts very slowly.
- New fish: the Opah, a round, spotted moonfish with red fins.
  - It lives at Yellow Drops, and only comes at night. Each fish there then has a 1 in 10 chance to be an Opah.
  - It is usually near 100 cm long. It can be from 50 cm to 200 cm, and gives 20 to 80 fishing points.
  - Its favourite bait is the Throbbing Cherry. It also takes Cheese, but not as often. It takes no other bait.
  - The Mardan swords can call it with Fish Summon after you catch one. It swims at 1.5 times the usual speed.
- New fish: the Flap Flap, a brown cownose ray with long wings, a thin tail and a smile on its belly.
  - It lives at East Harbor, at all times of day. It comes as often as each of the other 6 normal fish there.
  - It is usually near 80 cm long. It can be from 40 cm to 140 cm, and gives 10 to 50 fishing points.
  - Its favourite bait is the Evy. It also takes the Petite Fish, but not as often, and sometimes the Bomb Nuts. It takes no other bait.
  - Sam can ask for it in his fishing quests.
  - The Mardan swords can call it with Fish Summon after you catch one.
- New fish: the Pupfish, a small blue fish with shiny scales and a thin yellow tail.
  - It lives at the oasis of Muska Lacka, at all times of day. Each fish there has a 1 in 10 chance to be a Pupfish.
  - It is usually near 20 cm long. It can be from 10 cm to 50 cm, and gives 25 to 150 fishing points.
  - Its favourite baits are the Mimi and the Prickly. It also takes all other baits, but not as often. It does not take the Poisonous Apple or the Fruit of Eden.
  - Devia can ask for it in the fishing quests.
  - The Mardan swords can call it with Fish Summon after you catch one. It swims at half the usual speed.
- New fish: the Ika, an orange firefly squid with large yellow eyes. At night, it lights up with rows of small blue lights. At other times of day, you cannot see the lights.
  - It lives at Yellow Drops, at all times of day. It is one of the 4 normal fish there. Nonkies no longer live there.
  - It is usually near 80 cm long. It can be from 40 cm to 140 cm, and gives 15 to 60 fishing points.
  - Its favourite bait is the Petite Fish. It also takes the Evy, the Gooey Peach, the Bomb Nuts and Cheese, but not as often. It takes no other bait.
  - The Mardan swords can call it with Fish Summon after you catch one. At night, its lights are on there too.
- New fish: the Tuna, a bluefin tuna with a dark blue back and a yellow stripe. It is the living fish of Goro's Frozen Tuna.
  - It lives at East Harbor, at all times of day. It comes as often as each of the other 6 normal fish there.
  - It is usually near 120 cm long. It can be from 60 cm to 250 cm, and gives 25 to 100 fishing points.
  - Its favourite baits are the Petite Fish and the Throbbing Cherry. It also takes the Evy, but not often. It takes no other bait.
  - Sam can ask for it in his fishing quests.
  - The Mardan swords can call it with Fish Summon after you catch one. It swims at 2 times the usual speed.
- New fish: the Moon Ray, a round stingray with pale spots and a pale belly. Its back glows yellow at all times of day, like the liquid of Yellow Drops. A soft yellow light shows around its edges.
  - It lives at Yellow Drops, at all times of day. It is one of the 4 normal fish there. Tartons no longer live there.
  - It is usually near 80 cm long. It can be from 40 cm to 160 cm, and gives 20 to 80 fishing points.
  - Its favourite bait is Cheese. It also takes the Evy and the Prickly, but not as often. It takes the Petite Fish, but not often. It takes no other bait.
  - The Mardan swords can call it with Fish Summon after you catch one. It swims at 0.75 times the usual speed.
- New fish: the Skeleton Garayan, the living bones of a Mardan Garayan.
  - It lives only in the Dark Shrine. 3 of each 20 fish there are Skeleton Garayans. The other fish are Nilers.
  - It is as long as a Mardan Garayan (50 cm to 160 cm) and gives half the fishing points (50 to 200).
  - Its only bait is the Poisonous Apple.
  - The Mardan swords can call it with Fish Summon after you catch one.
- At Matataki Waterfall and East Harbor, all fish turn toward you every 10 seconds. This keeps them in reach.
- Queens is a fishing spot. A sign on the north bank of the canal opens the fishing menu. The fish are 6 Bobos at a time, and the bridges, pipes and walls keep them in the canal.
- Fish do not go through thin walls when they swim south.
- The character's shadow does not fall across a fish that they hold up.
- The Dark Shrine is a fishing spot. Climb the ladder behind the urn and use the sign on the scaffold.
- Yellow Drops is a fishing spot. A sign on its west bank opens the fishing menu. The bank is now wider at the water, and the water is higher. The fish are Moon Rays, Ikas, Negies and Bons. Walls keep them in the open water.
  - All fish at Yellow Drops glow, in the water and when you hold them up.
- Brownboo is a fishing spot. A sign at the pond end of a boardwalk opens the fishing menu.
  - The fish are Piccolys and Gummies, and sometimes a Garayan. They glow when you hold them up.
  - The line and the fish cannot go through the 3 rocks.
  - A float that lands at the top of a ladder falls into the pond.
  - The villager who stood at the sign is now farther along the boardwalk.
- Casts at Queens, Yellow Drops and other spots are better.
  - At Queens and Yellow Drops, the line gets longer as the float flies. Thus, it reaches the water from the high banks, and the bait hangs where the fish swim.
  - The fish of Yellow Drops swim nearer the surface.
  - A cast from low in the Queens canal stops at the walls. All casts stop at the legs of the bridges.
  - The game reels in a float that is behind a wall, in a bridge leg or below the bridge that you stand on.
  - The float does not jump onto a deck or pipe above it.
  - At all spots, the game does not reel in a cast while it flies above the water.
- The fishing camera points at the float, not at the point between you and the float.
  - It stops at walls as when you walk.
  - It is lower at the high bank of Yellow Drops. In the Queens canal, it stays below the tops of the walls.
  - After the close-up of a catch, it goes back to its last position.
- The water of the Queens canal changes with the time of day. The fish move with it.
  - It is low in the morning, usual in the afternoon and at night, and high at dusk.
  - At low tide, a ladder on the south wall goes down to the canal floor. You can walk in the water there, and fish from a second sign below the east bridge.
  - At other tides, the ladder tells you that the tide is too high.
  - If you are on the canal floor when the tide rises, you go to the dock of East Harbor.
  - The low canal has mist below the waterfalls, and ripples around you.
- In the morning, at low tide, the Queens canal can have a Baron Garayan (1 fish in 125, as at the Garayan spots). It never has a Mardan Garayan, unless Mardan Twei's second chance gives one.
- Piccolies bite only the Mellow Banana, and they like it fully. In the original game, they took most baits and liked the Evy best.
- You can use the Fruit of Eden and Cheese as bait. Only the Baron Garayan takes the Fruit of Eden, and only the Opah and the Pupfish take Cheese.
- Fishing fights: a hooked fish now fights, and you can lose it.
  - For the first second, the fish swims straight away from you. After that, it changes direction at random. Each change is at least 30 degrees and goes to the other side.
  - Point the left stick opposite to the direction of the fish, as the screen shows it. A stick at rest points toward you.
  - Two thin rings at the float show where to pull, and an Aquamarine shows where your stick points. In the inner ring, you pull. In the outer ring, you hold. The rings are wider for small fish.
  - To pull fills the blue tension bar, and a full bar lands the fish. To hold keeps the bar as it is. All other directions empty it.
  - The bar starts empty. It fills in 3 seconds and empties in 5 seconds. A miss in the first second does not change it.
  - If the bar becomes empty, the fish gets away with the bait.
  - Perfect Catch: if the stick never leaves the rings, you get bonus fishing points. The bonus is a third of the length of the fish in centimetres, rounded up.
  - Longer fish change direction more often. A 30 cm fish does it each 3 to 6 seconds, and a 300 cm fish each 1 to 2 seconds. A 450 cm fish does it each 0.7 to 1.4 seconds.
  - The fish becomes tired in the first 20 seconds, and the time between changes increases by up to 3/7.
  - The Fishing Fights option (Options, Expanded page) is on by default. When it is off, you land each hooked fish, as in the original game.
- In a fishing fight, Toan's rod follows the left stick as the screen shows it. He leans the rod where you point, and pulls when you pull the stick toward him. He does not turn with the stick.
- From the canal floor in Queens, you can fish in the full canal. The waterfalls of Queens now hide Toan when he is behind them.
- Matataki and East Harbor have 6 fish in each session, and Muska Lacka has 5. This is 1 more than in the original game. Norune still has 4.
- Only Toan can fish at Norune, Matataki, Muska Lacka and East Harbor, and the signs tell the allies this. All characters can fish at Queens, Brownboo and Yellow Drops.

### From Chronicle

- Fish sizes go smoothly up to the maximum of each kind. Before, too many fish were at the maximum.

## Quests

- A villager with a quest has one more choice below Talk. It is "Got anything for me?" when they have a quest to give, and "About the quest." during the quest. Other villagers do not change.
- Monster Slayer quests: Macho (Norune), Gob (Matataki), Jake (Queens) and Chief Bonka (Muska Lacka) ask you to defeat monsters.
  - Each quest is for 8 to 18 monsters of one kind, in a dungeon that you visited. Each dungeon has 4 possible kinds. In Divine Beast Cave, these are Master Jackets, Dashers, Mimics and Dragons.
  - Macho's first quest is always for Dashers in Divine Beast Cave.
  - Only kills in that dungeon count, also those of stronger versions. The game tells you when you have them all.
  - Each quest pays a Powerup Powder. You can ask for a new quest each time. Two quests at the same time are never for the same kind.
- Fishing quests: Pike (Norune), Pao (Matataki), Sam (Queens) and Devia (Muska Lacka) ask you for fish from their waters.
  - They ask for 2 fish of one kind, or only 1 for a Garayan. Alternatively, they ask for a fish of a given length, in a range of 5 cm (10 cm for Sam).
  - They pay in fishing points.
  - Pao's waters are Peanut Pond and the waterfall. Sam's waters are East Harbor.
  - After you complete 3 of Sam's quests, you can see the fish of East Harbor below the water, as at all other spots.
- Item hunts: a villager tells you about a rare item on the back floors of a dungeon.
  - Laura (Norune): a Medusa Powder in Divine Beast Cave.
  - Ro (Matataki): a Warp Powder in Wise Owl Forest.
  - Phil (Queens): the Queen's Shell Ring in Shipwreck.
  - Zabo (Muska Lacka): a Hardening Powder in Sun & Moon Temple.
  - After you hear about the item, it can be in a small chest on each back floor of that dungeon. The chance is 1 in 3 until you find it. You keep the item.
- Yellow Drops quests start after all 6 characters are in the party.
  - Ledan's puzzle pays a Magical Crystal. Put the 4 items that the people of Blue Terra needed, in order, in the first 4 slots of your bag, and show him.
  - Samba's challenge pays a Map. As Toan, with only the Dagger, clear the back floor of Moon Sea floor 7. Its healing springs are dry. If you use a different member or weapon, or throw an item, the attempt ends.
  - While you carry the Map, each floor shows its map from the start. While you carry the Magical Crystal, each floor shows its monsters. The Maps and Magical Crystals of the floors become other items.
- After you give Marnia (Yellow Drops) the Clay Doll and get her Sun, she has a quest about a giant fish that looks like the sun.
  - Ask Pike (Norune) about it. He tells you to catch a Manbo. You can also ask Ruty (Queens), but he does not know.
  - Catch a Manbo and tell Marnia. After that, the fishing prize exchange has the Sun for 500 FP.
  - A window shows each new task when the conversation or the catch is over.
- The journal has a Quests page after Miracle Chests. For each current quest, it shows who gave it and where they are, what it asks and your progress. It also shows when a quest is complete and its giver waits for you.

## Developer tools

- Enemy roster: puts the monster kinds that you select on each dungeon floor from the next dungeon visit, in debug mode. Type them in the "enemy roster" row of the developer menu, or use `--roster 20!,60`.
- The enemy roster refuses a roster that it cannot use, and tells you which kinds to add or remove. The Ice Queen (80) and King's Curse (81, 82) must have a different kind with them, because they need Ruby or Ungaga in the party.
- Staged recordings ([recording.md](expanded/docs/recording.md)):
  - `--stage` starts the party of a save on a dungeon floor, with the member, weapon and monsters that a clip needs.
  - `--event-log` writes damage, kills, life, weapon HP and sounds as JSON lines.
  - `scripts/port/clip.py` records a clip next to the same run with Weapon Abilities off.
- Fishing stages ([recording.md](expanded/docs/recording.md#fishing)):
  - `--stage` can start at a fishing sign in a town, with a bait and a set time of day. It uses the game of the save, with debug mode off.
  - `--event-log` records casts, bites, hooked fish, escapes, catches (kind, size, points) and lost bait.
- Town stages can put you in front of a villager, ready to talk (`villager`).
- Dungeon stages can start on the back floor of a floor (`back_floor`).

### From Chronicle

- Developer/boot menu, debug mode from `config.json` or a pad chord, and debug shortcuts on Select+L2.
- `--give` gives you items and weapons at the start.
- Text wipe (F9) compares the original picture text with the new runtime text.
- Gameplay documents and datapacks: extraction writes the item tables as documents. Datapacks next to the data folder can replace them.
- `dcdata publish-sound` writes the sound banks of the game as WAV and JSON, in the formats of ChronicleTwo.
