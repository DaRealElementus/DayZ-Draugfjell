# Draugfjell Bunker

A DayZ mod: a pitch-black underground settlement inside the mountain, an opening scene that ends badly, and a quest to get out.

**Status: never run in DayZ.** It was written without the game or DayZ Tools at hand. The scripts were checked against the
1.30 vanilla scripts by a home-made checker (names, argument counts, overrides), not compiled. Expect a round of fixes. See
"First start" below.

![floor plan](docs/floorplan.png)

Pictures are in `docs/previews`. They come from a stand-in renderer, not from DayZ.

## Install

1. Install DayZ Tools and DayZ Server from Steam and mount the P: drive.
2. Run `build.bat`. It builds the models, makes a signing key, and copies the mod to the game and the server on this PC. **Never share `Draugfjell.biprivatekey`.**
3. For other PCs: copy `build\@DraugfjellBunker` to the server **and** every client, and `Draugfjell.bikey` to the server's `keys`. Start both with `-mod=@DraugfjellBunker`.
4. Start the server on the Draugfjell map. The mod finds the spot with the most rock overhead by itself and writes it to `site.json`.

The mod has two PBOs. `DFB.pbo` holds the models, textures and sounds and needs DayZ Tools. `DFB_Scripts.pbo` holds the scripts and lies ready
in `packed`. After a script fix run only `install.bat`, that takes seconds. After changing a script yourself run `python tools/pack_scripts.py` first.

The map can be small: the bunker needs 272 x 163 m of ground at least 45 m above sea level, a 1 km map is enough.
The mod already poisons everything above ground (`gasOutside`). If you add gas zones of your own in `cfgeffectarea.json`, set their `NegHeight` to 0:
zones that reach down to the bunker show their gas there and hurt the infected in it.

Nothing has to be placed in the map editor. The mod decides where new characters spawn, so the map's own spawn points are not used.

### Packing by hand
If the script does not work with your version of DayZ Tools: copy `DFB` without `scripts` to `P:\DFB`, open Addon Builder, source `P:\DFB`,
prefix `DFB`, **Binarize on** (the models are not usable without it), and paste the line in `include.txt` into "List of files to copy directly".

## First start: what to check

Look in the server's `script_*.log` for `[DFB] bunker ready`, then make yourself admin (below) and go through this list:

| Check | If it is wrong |
|---|---|
| Textures: colours and relief look right | The PAA files come from my own encoder. Convert the images again with TexView |
| You can walk everywhere, bullets and hands stop at walls | Collision is in the models' Geometry, Fire and View LODs |
| It is black without a light, for every weather and hour | `bunkerEyeAccommodation` in `config.json` |
| Zombies walk through halls and round furniture | `scriptedPathing: 0` gives them back to vanilla AI |
| Doors open, and close behind you when powered | `DFB_Door` in `config.cpp` |
| The falling helicopter ends exactly where the wreck lies, without a jump | `DFB_Fall` in `DFB_Cues.c` |
| Every room on the touch screen can be pressed on its own, and glows green or amber | `DFB_Breaker` in `DFB_Structures.c`, `BOARD` in `tools/layout.py` |
| The wrecked helicopter stands on the pad, not in it or above it | `BuildCrash` in `DFB_Disaster.c` |
| Loud sounds (alarm, helicopter, horde) play for everybody inside | `DFB_Cues.c` |
| Night vision goggles show a picture in unlit rooms | `DFB_Dark.c` |
| The colonel leaves his chamber on his own feet, turns, aims and takes cover (`!bunker colonel` says what he does) | `DFB_Colonel.c`, `colonelBody: 0` gives him the body of an infected |
| K opens the Night Eye and shows a picture in the dark | `DFB_EyeView.c`, `DFB_EyeHud.c` |
| Holding B shows a bar, and the drowned cave turns the view blue below the water | `DFB_Hud.c`, `DFB_Senses.c` |
| The tram drives: from inside the tunnel rushes past the windows, from a platform you see it leave and arrive | `DFB_Tram.c` |

Filming: `!bunker shot`, `!bunker action` and `!bunker cut` set up scenes for a trailer, see [docs/TRAILER.md](docs/TRAILER.md).

## The quest

Every step is something you do with an item or a machine. The numbers are on the floor plan.

1. **Turbine.** Find the shaft and the blades, combine them, seat the rotor in the turbine: it stands
   upright in a pit, its head is at the end of the railed walkway (hold the rotor, use the machine).
   One running generator feeds one room. The **ignition coil** (workshop generator) and the **cable spool** (storage generator) bring that to two and three. The colonel's reserve line can make it four, see step 10.
2. **Touch screen** in the middle of the power station: it shows the map of the bunker. Touch a room to switch it. Green has power, amber can be switched on,
   dark means there is no generator running. The little lamps in the corner are your lines: one for each running generator. Powered doors cannot be broken. Packs of zombies go for the generators; repair them with a lug wrench or a hammer.
3. **Lockdown console** (Security powered): start the override and hold the room. It drops a blank keycard.
4. **Centrifuge** (Medical powered): take a sample from a dead zombie with the empty vial and spin it. It drops a biomarker.
5. **Radio** (Commons powered): every speaker crackles. Fit a new radio tube in the map room and a rescue pilot answers.
6. **Helipad roof** (Commons and Security both powered): take the tram to the Old Mine and pull the switch on the pad. About 26 seconds later the helicopter drops through the open roof, spinning and on fire, and burns on the pad from then on.
   Stay out of the yellow circle, it kills there.
7. **The crash.** Every room goes dark, one generator is wrecked, the works end fills with gas, zombies come through three ruptures.
   Each rupture has a few places (4 for one player, 8 for six). A dead zombie keeps its place taken for one to two minutes, so killing them buys you time.
   Do these in any order, then the last one:
   - **Masks**: from the red cross boxes with the green light. Seven hang in clean air: barracks, Hearth stop, Citadel stop, the hall in front of the Works stop,
     power station, turbine hall and old mine. Two more are in the gas (helipad, Works stop). They open before the crash, once the radio works. Lost yours? Take another. Without one the gas kills slowly.
   - **Ruptures** (helipad, tunnel, Works stop): put a steel plate over each, then bolt it with a wrench or hammer. A plate slows them, bolts stop them.
   - **Cracked isotope canister** (Turbine Hall powered): it lies by the wreck. Carry it to the lead cask in the turbine hall. A Geiger counter
     warns you, faster means close. **You cannot pick it up without a radiation suit**: yellow, in the lockers in the old mine, the turbine hall and at
     the Hearth stop, open from the helipad step on. The suit goes on by itself, your clothes land on the floor. In it you have about 5 minutes, without it 13 seconds
     right next to the canister. Whoever has no suit stays 5 m away, also in the tram: its far end is just enough.
     Radiation sickness: coughing, then vomiting, then burns. It fades slowly. Chelating tablets (a pack with your first suit, also in the labs) make it fade five times as fast.
   - **Ventilation** in the pump room (Commons and Workshop both powered): keep both on for 40 seconds while they come for you.
8. **Encoder** (Workshop powered): combine keycard and biomarker, encode the card.
9. **The colonel** has the key. His own men locked him into the test chamber at the west end of the shooting range, in the garrison (ramp at the back of the turbine hall, or from the citadel; Armory powered). You open it at the panel next to it, when you are ready. He shoots back, see below.
10. **Command post** (Armory powered): the key turns once, in one of three consoles. Each releases the shaft, and each gives you one more thing until the quest resets:
    **Reserve power** (one more room can have power), **Lockdown** (half as many zombies in the halls and in raids) or **Arms locker** (grenade launcher and grenades). The rest of the garrison hears the siren.
11. **Lab door** (Labs and Security both powered): take the tram to the Labs and use the card. Behind it a ramp winds 12 m down round an open shaft to the dive dock.
12. **The drowned cave.** The flood door between dock and Lab A only opens from the lab side, so somebody has to go round through the water.
    The dive locker puts the wetsuit on you and gives you a tank. What you wore lies on the floor.
    Go in, find the way through the maze, and pull the lever on the other side. Everybody else can then walk in.
13. **Three purge valves** in Lab A. Each one lets protozombies out.
14. **The Growth** in Lab B. Kill it, take its core, burn it in the incinerator.
15. **NBC lockers** put suit and mask on you. What you wore lies on the floor with everything in the pockets. Works again after a death. Then use the exit hatch. Outside is gas, fog and zombies.

No set of three rooms covers everything, so you go back to the touch screen again and again.
Parts that get lost come back.
The quest resets 45 minutes after someone escapes.

## The tram

One tram runs between five stops: Hearth, Old Mine, Works, Labs and Citadel. It has its own batteries and needs no power.

- **Only the tram** goes to the old mine, the farm, the shrine and the helipad (stop Old Mine), and to the labs and the drowned cave (stop Labs).
  Their platforms lie behind a gate that opens while the tram stands there. The other three stops can be walked to as well.
- Inside, press the button of the stop. On every platform a call post brings the tram to you. There is only one: whoever takes it leaves the others waiting.
- It takes 8 to 23 seconds, plus a few for the doors. The bell on arrival is heard by what stands nearby.
- **Stay off the track.** It kills infected and throws people aside, badly hurt.
- The cracked canister has to come out by tram: have it waiting at the Old Mine. It radiates everybody near it who wears no radiation suit.
- `tramSpeed` in `config.json`: metres a second, 9. `tramPicture` 0: the tram still takes you there, but you see nothing move. Try it if the game crashes on a ride.

## Going down, and game over

- Whoever would die inside the bunker goes down instead: out cold, no more harm, and the infected leave them alone. There is no time limit.
- **Everybody sees a red pointer** to them, through walls and from any distance, with or without the implant.
- **Help up:** bare hands, look at them, hold F for 8 seconds. An epinephrine injector does it at once. They get up with 35 health: gas, radiation and
  cold water hurt again after 6 seconds, so bring them a mask first.
- **Nobody left standing for 8 seconds: game over.** The quest starts from the beginning, all carried gear and all implants are gone, and everybody
  wakes up in the barracks with the starter kit. Somebody who is still in the intro counts as standing. Alone, every time you go down is a game over.
- The intro and the surface kill as before. Logging out while you are down counts as a death: you come back in the barracks, with your gear.
- `config.json`: `downed` (0 = plain DayZ death), `gameOver` (0 = when all are down they die and come back with their gear, the quest goes on),
  `gameOverSeconds`, `reviveHealth`. Admins: `!bunker down` puts yourself down, `!bunker revive` gets everybody up.

## The tracker implant

Everybody starts with an injector. Take it in your hands and use it once. It stays in through a death, until a game over. The keys are in Options > Controls, "Draugfjell Bunker".

| Key | Does |
|---|---|
| always | Names and distances of your friends, through walls |
| always | Your own body in numbers: a bar over each of the game's icons in the bottom right corner. Health, blood (0 = dead, not 0 = empty), warmth (up = too hot, down = too cold), water and food. A Static close by makes them drift and hides the numbers |
| **J** | Map with everybody on it. Left click sets a waypoint for the whole team, right click removes yours. Rooms on your own level are bright. You can walk while it is open |
| **H, hold and let go** | Sonar. The longer you hold, up to 2.5 seconds, the wider and farther: a tap covers 90 degrees ahead up to 14 m, a full charge everything around you up to 35 m. It paints a grainy picture of walls, furniture and, in orange, infected. Each place goes dark within a second, and a weaker echo lights it up once more; turn around to see what is behind you. It shows where they were, not where they are now, and what is behind walls comes back in blue: half a charge goes through one wall, a full one through two, and every wall costs 5 m of range. A tap stops at the first. It is ready again after 4 seconds and heard up to 5 m away, a full charge after 12 seconds and up to 14 m |
| **K** | Night Eye, see below. Not part of the implant, but in the same list of keys |
| **Middle mouse button or N** | Ping what you look at, for everybody with an implant: white a place, orange an infected, green an item. 20 seconds |

`config.json`: for a full charge: `sonarRange`, `sonarWidth` (degrees), `sonarWalls`, `sonarSeconds`, `sonarNoise` (0 = silent), `implantBars` (0 = none), `pingSeconds`.

## Stealth, night vision and diving

- **Light.** The infected see no better than you. In a powered room, with your own lamp on, or within 5 m of a friend's lamp, they notice you as
  before. In the dark it is about a third of the distance. Running and shooting are heard all the same.
- **Behind their backs.** An infected notices you in front of it, 70 degrees to either side. Behind it, it is less than half as far.
- **Breath.** Hold **B** (Options > Controls, "Draugfjell Bunker"). In the dark, standing still or walking, no infected notices you while you hold it, not even next to you.
  It lasts 25 seconds walking and 50 standing still, and is back after 5. Letting go stays quiet for about a second. If you run out you gasp, and whatever is within 3 m comes to look at that spot.
  You then have 4 quiet seconds to walk away from it, not run. Gasp again within 20 seconds and you do not get them.
  One that hunts you loses you after about a second of held breath in the dark. In the light it does nothing, and running gives you away.
- **Voice chat.** The infected hear you talk: about 3 m for a whisper, 10 m for talking, 25 m for shouting, in the light and in the dark. Talking also ends a held breath.
- **Radios.** Everybody starts with a radio and a battery, switched off. Put the battery in, switch it on, and choose the same frequency as your team. It speaks out loud
  on the other end: infected within 5 m of whoever listens hear it. Switch it off when you hide.
- **Decoy.** Leave a radio that is switched on somewhere on the floor and whisper into another one on the same frequency. Infected within 18 m of the one
  on the floor walk over to the voice and stay as long as you keep talking. The ones close to you still hear the whisper. One that already sees you is not fooled. Voice chat needs `disableVoN = 0;` in `serverDZ.cfg`.
- **Losing them.** One that already hunts you goes to where it last noticed you, listens there and gives up.
- **Night Eye.** One dose per player from the locker in Ordnance (Armory powered). Inject it once, it stays through a death until a game over. **K** opens and closes it. No goggles and no
  pulse: it scratches the room into the dark, stroke by stroke, without a sound or a light.
  - **Stand still** and the picture gets denser and reaches from 7 up to 30 m within 3.5 seconds. Walk, and it falls apart to a few smears.
  - **Embers** are alive, and smear where they walk. Friends are pale blue. A Static gives nothing: it is a hole in the picture.
  - **Red floor** is where that infected would notice you right now. It grows when you run or stand in the light, shrinks when you crouch, and is gone while you hold your breath.
  - 45 seconds standing still, 25 walking, then it has to rest (the pale bar). A lit room, a lamp on you or close by, or a shot within 14 m blinds you for a moment and closes it.
  - It does not see through walls and shows no distances: that is what the sonar is for. It does not work together with goggles, which are rare loot.
- **Diving.** DayZ has no water below ground, so you walk along the bottom instead of swimming. A full tank lasts 200 seconds, the direct way
  takes about 110. Three air pockets each hold a spare tank. The compressor on the dock refills tanks (Labs powered). Without air you have one breath,
  then you drown. Without a wetsuit the cold hurts. Drowned soldiers stand in the passages: holding your breath also stops the bubbles.

## Project Draug

Eight papers hang on the walls: Medical, barracks, Ordnance, security, officers' quarters, range, Lab A and Lab B. None is needed for the quest. They tell what the injections were for and where each
kind of infected comes from. Use key to read, use key or a few steps away to put it down. The last one lists the names of whoever is on the server.

**The colonel** is no infected. He walks, takes cover and shoots with a rifle:
- You hear him work the bolt and see a red light about a second before he fires. Three to five shots, then he moves.
- Sandbags, crates and walls stop every bullet. Crouch behind the low ones. Running makes you hard to hit, standing still close to him is deadly. A vest takes 40% off.
- A rising whine instead of the bolt means the Leash: it jams your implant for 20 seconds and sends three infected at you.
- He falls back three times on his way to dying. His health is `officerHealth`, more with every player (`bossPerPlayer`).

**The Leash** is the device he carries. There is one, with 8 charges, and no way to get more. Every charge he fires is one you do not get. When he is dead it lies next to him.
Hold it, face the target (up to 35 m, nothing in between), use the action. Without a target it keeps the charge.

| Aimed at | Does |
|---|---|
| ordinary infected | it and up to 4 around it fight for you for 30 seconds, then come back to their senses |
| Hulk, Rattler, Crawler | this one fights for you for 15 seconds |
| the Growth | stands still for 5 seconds |
| Static | does not obey, and gets angry |
| a player | no damage, but the implant is only noise for 20 seconds |

Whatever obeys carries a blue light. It is loud: infected within 18 m hear it.

## Ammo

Magazines are filled straight from an ammo box, nothing has to be unpacked. Magazine in your hands and a matching box on you: hold the action
"Load from ammo box". Box in your hands: "Load magazines" fills every loose magazine it fits, one after the other. Half a second a round, as with
loose ammo. A magazine inside a gun has to come out first. Guns without a magazine still need loose rounds: scroll to "Unbox".

## Commands

| Chat | Does |
|---|---|
| `!intro` | Plays the opening scene again. Type it twice: it drops your gear and ends with your death |
| `!quest` | What to do next, where, and what has no power yet. After 8 minutes without progress everybody gets it by itself |
| `!bunker colonel` | What the colonel does right now. `colonel free` lets him out, `colonel again` puts him back behind the door with 8 charges (admins) |
| `!bunker leash`, `!bunker eye` | Gives you a Leash or a dose of Night Eye to try out (admins) |
| `!bunker why` | What the nearest zombie thinks of you, for when it does nothing (admins; also in the script log) |
| `!bunker status` | Quest stage, power, number of zombies (admins) |
| `!bunker tp <area>` | Teleport, for example `tp power`, `tp laba`, `tp p2`. Area names are in `tools/layout.py` |
| `!bunker stage <0-12>` | Jump to a stage |
| `!bunker power` | All generators running |
| `!bunker reset` | Start the quest over |
| `!bunker resite` | Pick a new place in the mountain at the next start |

Admins are the SteamID64 numbers in `adminSteamIds`.

## Levels

The commons and the tram stops are at 0. Homes, chapel and turbine hall lie 3 m lower, the citadel 2 m higher, the old mine and
farm 4 m higher, the garrison 2 m higher, the labs 12 m down and the flooded cave 16 m down. Ramps and the tram connect them all, nothing needs a ladder. When an
update changes the size of the bunker, the mod picks a new place by itself at the next start.

## Settings

Files appear in the server profile under `DraugfjellBunker` after the first start.

- `config.json`: `hallCrowd` and `roomCrowd` (zombies per square metre), `startCrowd` (share of them around the barracks, where players start),
  `openingCrowd`, `openingHunters`, `openingRefill`, `openingZombies` (the calmer first step, until the first power is on), `roomPeaceMinutes` (how long a cleared room stays empty), `hunters` (how many chase one player at a time), `fightQuietSeconds` (no newcomers after a shot), `maxBunkerZombies` (server load), `crowdPerPlayer` (0.2: every living player in the bunker after the first adds 20%, so 100% alone, 180% with five; waves, raids and protozombies too), `maxBunkerZombiesEver` (never more than this), `slotSecondsMin` and `slotSecondsMax` (how long a dead zombie keeps its place taken), `breachSlots` (places for each rupture), `bossPerPlayer` (0.75: the Growth, the Hulk and the colonel get 75% more health for every player after the first), `hintMinutes` (0 = no reminders),
  `keepGear` (after death: 0 nothing, 1 clothes, guns, ammo, quest items and `keepItems`, 2 everything), `maxPoweredRooms`,
  `generatorRaidMinutes`, `breachWaveSeconds`, `gasDamagePerSecond`, `radiationPerSecond`, `radiationBare`, `radiationSuited`, `radiationFades`, `ventSeconds`, `introHordeSize`, `introGasSeconds`, `gasOutside`, `fogOutside`, `infiniteAmmoBoxes`, `boxFillsMagazineTo` (0.25: opening an ammo box fills one carried magazine up to a quarter, never further, 0 = off), `scratchProtection`.
  Stealth and diving: `stealth` (0 = off), `whisperRange`, `talkRange`, `shoutRange`, `radioRange`, `decoyRange` (0 = they do not hear it), `darkSight`, `breathSeconds`, `tankSeconds`, `drownPerSecond`, `coldWaterPerSecond`, `drownedZombies`, `colonelBody` (1 = a man, 0 = an infected with a rifle), `officerZombie` (that infected), `officerHealth`, `colonelGun`, `colonelDamage` (per bullet),
  `garrisonZombies`, `swimPose` (1 = try the game's swimming animation, untested).
- `loot.json`: what lies where. Tier 1 is the living quarters (pistols), higher tiers have the rifles, tier 5 is the garrison.
- `site.json`: position of the bunker, the intro set and the hatch. Move them by hand if you like.

### Hulk, Rattler, Crawler, Static
They mix with the crowd once the turbine runs; the Hulk only after the security console, in the bigger rooms.
- **Hulk**: one arm never stopped growing. Slow, ducks under doors, wrecks them, and hits everybody in front of it. You see every blow coming a second ahead: step aside. It soaks up more than a magazine: run, aim for the head, or use a grenade, which counts four times. The Growth in the last lab takes about three times as much.
- **Rattler**: a skeleton whose body stops bullets like plate armour. Shoot the skull, or use something blunt: wrench, hammer, bat. You hear its bones only while it moves.
- **Crawler**: runs along the walls and glows a soft green. Fast, dies quickly.
- **Static**: a soldier whose own implant never stopped sending. You cannot see it with any light; only the sonar shows it, in violet. Within 14 m, through walls too, it jams your implant: names, pings and the map
  drift around and show no distance, and from about 3.5 m they are gone. The crackle in your head gets denser the closer it is. Red pointers to friends who are down always stay right.
  Now and then a voice in the crackle calls you; only you hear it, and it does not tell where from.
  It takes a step or two, stands, and leaves you alone, whatever noise you make. **A sonar pulse that reaches it (same room or through an open doorway, inside the angle you sent it, or behind as many walls as the charge goes through) makes it shriek and come for whoever sent it, for 20 seconds.** So does a bullet.
  When it gets to you it says so. It jogs at most, and loses you like the others if you get into the dark and keep quiet. Dead, its body can be seen. It only turns up while somebody has an implant.

The Hulk and the Growth are sculpted in `tools/beasts.py` and move by `DFB_Giants.c`; `python3 tools/test_giants.py` checks the movement without the game.

`mutantShare` in `config.json` is how much of the crowd they are (0.1 = one in ten, 0 = none), `maxHulks`, `maxRattlers`, `maxCrawlers` and `maxStatics` how many at a time. `staticAngrySeconds`: how long it stays angry.
`!bunker static` puts one into the room you are in.
`!bunker shot hulk`, `rattler` or `crawler` shows you one. If you see a mummy inside one of them, try `!bunker body 2` and `!bunker body 3` (`1` is the normal way).

### Protozombie look
They use a vanilla zombie body for now. For the plain player look, set `model` under `DFB_ProtoZombie` in `DFB/config.cpp`
to the path of a complete survivor model that you have the right to use, and pack again.

## Changing the bunker

`tools/layout.py` is the whole map: rooms, doors, furniture, machines. Then:

```
python3 tools/build_assets.py            # models, textures, sounds, config.cpp, layout script
python3 tools/test_paths.py              # do the zombies get everywhere?
python3 tools/test_shots.py              # does anything invisible stop a bullet?
python3 tools/check_scripts.py <vanilla scripts folder> <file with vanilla classnames>
```

`config.cpp` and `DFB_LayoutData.c` are generated; edit the templates in `tools/build_assets.py`. Needs Python 3 with numpy and Pillow, and ffmpeg.
The first run downloads the source photos.

## Credits

Surface photos: [ambientCG](https://ambientcg.com), CC0. Models and scripts were made for this mod.

Pilot's voice: performed for this mod. Sounds: partly generated, partly mixed from recordings by dragon-studio, freesound_community, universfield, soundreality, stu9, ribhavagrawal, lusit_sven
and user 11325622 (names as in the downloaded files), plus a helicopter crash recording of unknown origin. Check their licences before you
publish the mod. The downloads are not in this repository: put them in `tools/audio/raw/` to mix the sounds again with `tools/sounds.py`.
