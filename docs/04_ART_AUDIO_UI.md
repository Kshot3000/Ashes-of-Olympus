# 04 Art, Sound and Interface

## The target

Kshot wants graphics in the class of Elden Ring. That game was made by a large studio over years, and matching its amount of content isn't realistic. Matching its *mood* in a small area is. Its images work because of strong shapes, one clear light, deep atmosphere and restraint, more than because of raw detail. All of those are free.

**The look in one line:** burnt marble, grey ash, one warm fire.

## Ten rules for every scene

1. **One subject.** Each view has one thing the eye goes to first, usually the region's landmark.
2. **One main light** with a clear direction, and a cooler, dimmer fill. Never light a scene evenly.
3. **Depth in three layers:** dark foreground, readable middle, pale distance. Fog separates them.
4. **Squint test.** Shrink a screenshot to 160 pixels wide. The path, the landmark and the enemies must still read.
5. **Colour is rationed.** The world is grey, ochre and black. Orange is for hearths and embers only. Gold is for gods only. Green appears only where a god has been released.
6. **Break every straight line.** Ruins lean, chip and sink. No two copies of a prop may be seen at the same angle and size together.
7. **Ground is never one texture.** Blend at least three, plus scattered stones and ash drifts against every wall.
8. **Something always moves:** ash, cloth, wheat, smoke or light.
9. **Texture scale matches.** 512 pixels per metre on the world, 1,024 on heroes and bosses.
10. **Faces are hidden where we can.** The dead wear funeral masks. It suits the story, and it avoids facial animation, which is our weakest area.

## Palette

| Use | Colour |
| --- | --- |
| Ash and stone | `#8C8880`, `#5B5853`, `#2E2C2A` |
| Dead wheat and bone | `#B8A98A` |
| Bronze, aged | `#6B5B3A`, with green `#4F6B5E` |
| Hearth and embers | `#FF8A2A` to `#FFD08A` |
| Ichor and gods | `#E8C15A` |
| Released earth | `#3A3226`, shoots `#6F8F3E` |
| Blood | dark, `#4A1512`, used little |

## Unreal settings

- **Lighting:** Lumen for global light and reflections. One directional light, a sky light, sky atmosphere, volumetric clouds and exponential height fog with volumetric fog on.
- **Geometry:** Nanite on all static scenery. Virtual Shadow Maps on.
- **Upscaling:** Temporal Super Resolution, 67% internal resolution at 1440p.
- **Exposure:** a narrow range, set in each region's lighting preset. Presets are data, one for each time of day. Only Dusk exists until M5. Automatic exposure ruins mood.
- **Post-processing:** slight film curve, slight vignette, low bloom, motion blur at 0.25 with an off switch. No chromatic aberration, no strong depth of field in play.
- **Ash:** a Niagara system that follows the camera, 3,000 particles or fewer, plus a "settled ash" layer in the master material that covers surfaces facing up. One slider controls it for the whole world.

## Performance budget

Target: 60 frames a second at 1440p, High settings, on one RTX 3090. That is 16.6 ms a frame.

| Part | Budget |
| --- | --- |
| Lumen | 4.0 ms |
| Shadows | 2.5 ms |
| Nanite and base pass | 3.5 ms |
| Fog, clouds and particles | 2.0 ms |
| Upscaling and post | 2.0 ms |
| Game logic on the CPU | under 8 ms, in parallel |

Most players will have a weaker card. From milestone 3, also test the Medium preset with a 1080p, 60 frames a second goal, and before release borrow or ask someone for a run on an 8 GB card.

## Free assets, and what each licence allows

The budget is $0. Only use a source in this table, or add one to `tasks/ASSETS.md` after checking its licence.

| Source | Good for | Terms, checked 25 December 2026 |
| --- | --- | --- |
| [Megascans on Fab](https://blendedboris.com/our-blog/tpost/megascans-free) | Rock, ground, ruins, plants. The base of the whole look | Free since November 2026, with no end date given, so download early. [Fab's licence summary](https://www.fab.com/eula?lang=en) allows shipping in a game, and sharing with collaborators through a private repository, but not redistributing the files |
| [Game Animation Sample](https://www.unrealengine.com/blog/game-animation-sample) from Epic | Player movement: 500+ animations | Free. Confirm the terms on its Fab page |
| [Paragon and Infinity Blade](https://dev.epicgames.com/documentation/unreal-engine/free-epic-games-content-for-unreal-engine) from Epic | Stand-in characters, weapons, effects | Free. Confirm the terms on each Fab page. Widely recognised, so replace or heavily rework before release |
| [Quaternius animation library](https://quaternius.com/packs/universalanimationlibrary.html) and [library 2](https://quaternius.com/packs/universalanimationlibrary2.html) | Combat and movement clips | CC0. The free tier is only part of each kit |
| [Cosindra combat clips](https://cosindra.itch.io/free-combat-animations-ue5-manny) | Dodge roll, parry, sword thrust, hit reactions, made for Unreal's Manny skeleton | Free for commercial games. Don't redistribute the files. AI-made, so it counts for Steam's disclosure |
| [Mixamo](https://helpx.adobe.com/ca/creative-cloud/faq/mixamo-faq.html) | More melee clips and creature stand-ins | Royalty-free in games, per Adobe's FAQ, which dates from 2021. Needs an Adobe ID, so Kshot must download |
| Poly Haven, ambientCG | Skies, textures | Known as CC0 sources. Confirm on the page when downloading |
| Freesound | Sound effects | Each sound has its own licence. Use CC0 only |
| Blender | Making and fixing models | Free software |

Rules:

- Log every asset in `tasks/ASSETS.md` before importing it: name, link, licence, credit required, date, where used. Save a copy of the licence page beside the download. The credits screen is built from this list.
- Free assets can go into a game that is sold, if their licence says so. What isn't allowed is handing out the asset files themselves, which is why they stay out of the public repo.
- **Do not use anything tagged NoAI**, or anything whose terms forbid AI tools, until Kshot decides. Whether an AI agent may handle such files [is unsettled](https://forums.unrealengine.com/t/licensing-question-mcp-plugin-use-with-assets-marked-no-ai/2732904).
- Never use ripped assets from any game, Elden Ring included.
- No "personal use", "non-commercial" or "editorial" licences.

## The hard art problem: Greek armour and gods

Good free Greek armour and unique bosses are rare. In this order:

1. **Combine.** Take a free base body, and build bronze pieces in Blender: helmet, breastplate, greaves, round shield. These are simple curved shapes and suit scripted modelling. Texture them with free scanned metal.
2. **Hide.** Cloth, masks, hair, ash, smoke and backlight. Demeter is mostly robe and hair. Poseidon is mostly water. Hades is a seated figure.
3. **Sculpted stone.** Museums publish scans of real Greek sculpture. Check each scan's licence. Gods who are part statue suit the story.
4. **Ask Kshot.** Put a request in `tasks/BLOCKED.md` with a picture of what is needed.

## Animation priorities

Player attacks and dodge first, then hit reactions, then enemy wind-ups. Everything else can be rough. A wind-up is good when a still frame names the attack.

## How graphics get improved

Fixed camera points named `SHOT_01` and up are placed in every level. `scripts/shots.sh` saves one image from each to `reports/shots/<date>/`. For each art task:

1. Take the "before" shots.
2. Change one thing.
3. Take the "after" shots.
4. Check them against the ten rules, and write one line on each rule that fails.
5. Keep the change only if it is better and inside the performance budget.

Kshot looks at the shots and writes direction in `tasks/DIRECTION.md`. Claude can also review shots when Kshot asks.

## Sound

- **Music is rare.** Exploration has wind, wood, cloth and distance. Bosses have music. The hearth has a single lyre.
- **Instruments:** lyre, aulos (a reed pipe), frame drum, low voices, bronze struck and bowed. No choir shouting in Latin.
- **Each god has a rhythm** that matches their attacks. Demeter's is a slow swinging three.
- **Sound carries information.** Every enemy attack has its own wind-up sound, heard 0.4 seconds or more before the hit.
- **No spoken dialogue at first.** Subtitled text with a short murmur or breath. This costs nothing and suits the mood. AI-made voices would need a licence check and Steam disclosure.

## Interface

- During play: health, stamina and focus at top left, quick slots at bottom left, obols at bottom right, boss name and bar at bottom centre. All fade out after 4 seconds outside combat.
- Font: one carved-looking open-licence font for titles, one plain and readable font for everything else. Minimum 24 pixels tall at 1080p.
- Death screen: the word **OWED**, white on black, for 2 seconds. Boss defeat: the god's name, then either **BOUND** or **RELEASED**. Lighting a hearth: **SIT DOWN**.
- Menus are ink on pale stone. No glowing fantasy frames. Everything works by gamepad alone.
