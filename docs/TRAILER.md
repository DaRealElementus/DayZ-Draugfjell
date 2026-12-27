# Filming a trailer

You need your SteamID64 in `adminSteamIds` in `config.json` (no restart needed; if you are not on the list, `!bunker` tells you your number and writes it to `not_admin.txt` next to `config.json`). All commands are typed in the chat.

| Command | What it does |
|---|---|
| `!bunker shot <name>` | builds the scene and puts you on your mark |
| `!bunker action` | starts it 4 seconds later, so you can close the chat first |
| `!bunker cut` | removes the scene and puts the quest back where it was |
| `!bunker ghost` | for the camera player: infected ignore you, nothing hurts you. Again to switch it off; `cut` and the intro switch it off too. |
| `!bunker bring` | brings everybody inside the bunker to where you stand |

While a scene is up the saved quest is not touched, no crowds spawn, and the mod's messages and bars stay off the screen. Finish with `!bunker cut`.
Afterwards you stand where the last scene was: `!bunker tp` takes you to the start.

| Scene | What happens | How to film it |
|---|---|---|
| `gunfire` | The 58 m service corridor, black. Eleven infected wait 20 m ahead and run on action. You get an M4 and three magazines. | Torches off. Wait two seconds in the dark, then short bursts. Second take: a friend shoots, you stand beside them with ghost on and watch the flashes. |
| `sneak` | The firing range with two soldiers who can really hear and see you. Night vision is on the floor (needs its strap on your head). No action needed. | Crouch past the first one, hold B when you are next to it. Look up at its face as you pass. |
| `horde` | Station 2: a distant howl, then 26 infected come running. M4, magazines and a road flare. | Light the flare, throw it ahead, let them run into the red light. |
| `crash` | The roof opens and the helicopter comes. It hits 26 seconds after action. | Stand on the mark (closer than 12 m hurts), look up at the opening. Do one take from the south door too. |
| `dive` | The dock with wetsuit, gloves and a full tank, two drowned soldiers in the passages. | Dress first. Walk in slowly and look down as the water rises, then go under with a torch in your hand. |
| `boss` | It stands in the dark. On action it roars, glows and shudders for 3 seconds, then it comes for you. | Torch off before action, so its own glow is the only light. Second take: back away from it as it charges. |
| `screen` | The dark touch screen. Three rooms light up one after the other. | From the mark, slowly walk closer. |
| `lights` | The cavern goes from black to lit. | From the mark, stay still. |

Everything is filmed in first person, through the eyes of whoever records. To make sure of it, set `disable3rdPerson = 1;` in `serverDZ.cfg` and restart the server.

Recording: the tilde key hides the game's HUD. Record at 60 pictures per second if you can, keep the game's sound on, leave three seconds before and after every take.
