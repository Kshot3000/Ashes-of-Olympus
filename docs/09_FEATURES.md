# 09 The Elden Ring Feature List

Kshot's direction, 25 December 2026: the game should have all of Elden Ring's features, and it is **single-player only**. This document lists each feature, our own version of it, and the milestone that builds it. The *kinds* of features are shared by many games. The names, art, text, maps and numbers here must be our own. Never copy anything from Elden Ring's files, wiki text or item names.

"Demo" means milestone M4. Don't build a feature before its milestone.

## Checklist

### Exploring

| Elden Ring has | Ours | Built in |
| --- | --- | --- |
| Checkpoints | **Hearths** | M1 |
| Direction from checkpoints | **Leaning smoke.** A hearth's smoke leans towards the next main goal | M2 |
| Respawn points beside bosses | **Herms.** Roadside pillars with Hermes' head. After dying nearby, choose the herm or the last hearth | M2 |
| Jumping, platforms, no-damage falls | Jump and fall rules, below | M1 |
| Stealth | Crouch, tall wheat, backstabs, thrown pebbles | Demo |
| Torch and lantern | **Clay lamp**, on the belt or in the hand | Demo |
| Travelling merchants | **Pedlars**, first one at the Crossroads | Demo |
| Hidden walls, locked doors with keys | False walls sound hollow. **Honey cakes** open doors guarded by stone dogs | Demo |
| Connected open world | **One country**, below | M5 |
| Mount with double jump | **Arion**, below | M5 |
| Updrafts for the mount | **Breath of the Winds** | M5 |
| Map, map pieces, markers | **Painted shards**, below | M5 |
| Fast travel | Between lit hearths, from the map, when not in combat | M5 |
| Day, night and weather | Below | M5 |
| Small dungeons | **Tombs, sea caves and silver mines**, below | One in the demo, the rest M5 on |
| Field bosses, dragons | Below | One in the demo, the rest M5 on |
| Arena prisons | **Oath Rings**: a circle of stones that holds one sworn duel | M5 |
| Item-carrying critters | **Bronze crickets**. Hit one before it hops away | M5 |
| Teleport gates | **Threshold doors**: a door frame alone in a field | M5 |
| Puzzle towers, painting clues | **Vase paintings**: find the place that was painted | M6 |
| Underground region | The House Without Guests | M9 |
| Hidden optional region | **Tartarus**, under the House | M10, if Kshot wants it |

### Fighting

| Elden Ring has | Ours | Built in |
| --- | --- | --- |
| Light, heavy, charged, running, jumping attacks | Document 02 | M1 |
| Guard, parry, critical hit, backstab, posture break | Document 02 | M1 |
| Guard counter | **Answering Blow**, below | M1 |
| Two-handing | Strength counts as 1.5 times higher | M1 |
| Swappable weapon skills, affinities | **Forms** and **tempers**, document 08 | M2 |
| Status build-up | **Afflictions**, below | Two in the demo, the rest M5 on |
| Damage types | Below | Demo |
| Matching pair of weapons | **Paired arms**: two of one class share a two-weapon move set | M5 |
| Bows, crossbows, thrown weapons | Bow, and the **belly-bow**, a real Greek crossbow | Thrown in M2, bows M5 |
| Fighting while mounted | On Arion | M5 |
| Summoned spirits | **Eidola**, below | M5 |
| Allies called for a boss | Story characters, at a **chalk name** by the gate | M5. Myrine is the first |
| Hostile invaders | Story characters who hunt you | M5 |
| Weapon and spell variety | About 25 weapon types and 40 spells in the whole game | Grows every milestone |

### Building a character

| Elden Ring has | Ours | Built in |
| --- | --- | --- |
| Starting classes and keepsakes | **Callings** and a **grave gift**, below | M2 |
| Levels and attributes | Six stats, document 02 | M2 |
| Armour, charms, equip load | Document 08 | M2 |
| Weapon upgrades with materials | Bronze and obols, below | M2 |
| Two flasks, shared charges | The Kylix's sips are split between **wine** (health) and **honey** (focus) at a hearth | M2 |
| Mixed flask | **The Krater**: mix two *tears* for one strong drink per rest | M5 |
| Two schools of magic | **Rites** and **Mysteries**, below | Rites in the demo, Mysteries M5 |
| Great bosses' powers | **Ember arts** | Demo |
| Boss weapons and spells | Hephaestus makes one of two things from each great boss's **keepsake** | M5 |
| Respec | **Pomegranate seeds**, below | Demo |
| Crafting | Below | M5 |
| Storage chest | At every hearth | M2 |
| Character creator, and a mirror to change later | Document 08 | M5 |
| Gestures | Twelve, some needed for secrets | M5 |

### The rest

| Elden Ring has | Ours | Built in |
| --- | --- | --- |
| Hub with people who move in | The Last Hearth | M2 |
| Quests told through people | Document 03 | M2 on |
| Several endings | Four | M10 |
| New Game Plus | Seven rising steps of difficulty, keep all gear | M10 |
| Online co-op, invasions, messages, bloodstains | **Left out. Kshot wants single-player only.** Allies and invaders are story characters | never |

## The world is one country

The surface world is a single connected map, `L_World`, using Unreal's World Partition, which loads the land around the player as they move. There are no loading screens outdoors.

The story gives us a gift here: **the sea has drained away**. Greece, Crete and Troy are joined by dry seabed, and the player walks or rides between them. When Poseidon is released the water returns, and causeways of floating wrecks keep every place reachable. Test this: no place may ever be cut off.

| Place | Centre on the map, in metres | Size |
| --- | --- | --- |
| The Shore and Last Hearth | (600, 600) | 300 x 300 |
| The Ashen Fields | (1200, 1200) | 600 x 600 in the demo, 1000 x 1000 from M5 |
| Tainaron, the way down | (1000, 300) | 200 x 200 |
| The Dry Sea | (2200, 900) | 1400 x 1000 |
| The Labyrinth and its island | (2400, 200) | 400 x 300 |
| The Ten-Year Field | (3400, 1700) | 900 x 900 |
| Foot of Olympus | (1300, 2600) | 600 x 500 |

The whole map is 4,000 x 3,000 m. That is far smaller than Elden Ring's, and a size we can fill. The House Without Guests, the Palace of Olympus and large dungeon interiors are separate maps, entered through a door or a lift.

- Olympus must be visible from everywhere outdoors. It is the direction finder for the whole game.
- **From the first level built, use `L_World` and these positions.** Moving a finished region later would be expensive.
- Land between regions holds one thing worth stopping for in every minute of riding.
- Regions 2, 3 and 4 are open from the moment Eleusis is. A player may go anywhere early, and be flattened. Document 03's fixed strengths apply.

## Arion, the mount

In the old stories Arion is an immortal horse, the child of Demeter and Poseidon. Ours is standing, planted to the knees in the wheat behind the Threshing Barn. Free him, and Hermes gives you the bridle.

- Whistle to call or dismiss. He appears in 0.8 seconds. Not indoors, and not in most boss arenas.
- Trot 7 m a second, gallop 13, sprint 16 for 4 seconds on his own stamina.
- Jump, and one more jump in the air. Falls are softer when riding, but one that would kill still kills.
- Mounted attacks: light and heavy on each side, and a charged one that drags the blade. Bows and spells work at reduced accuracy.
- He has 60% of the player's health. If he falls, the player is thrown and lies open for 1.5 seconds. Calling him back costs one sip of wine.
- Release Demeter and Poseidon both, and he gains a green or sea-dark sheen. Bind either, and he won't look at you. He still comes.

**Risk:** a convincing horse needs good animation, and good free ones are rare. Before building him, find a horse and rider animation set with a licence that allows sale. If there is none, ask Kshot. A bronze horse made by Hephaestus could move more stiffly and still look right.

## Map and travel

- The map starts as blank clay. Each region has 2 **painted shards**, found at roadside shrines that can be seen from far away. A shard fills in its part of the map, in the style of vase painting.
- The map shows found hearths, herms, dungeons, pedlars and the player's own markers (up to 50, in 6 shapes). It never shows unfound secrets.
- A marker can also be a pillar of light in the world. Up to five at once.

## Day, night and weather

The ash never lifts, but the sun still moves behind it. A full day is 60 minutes: **Ember Dawn** 10, **Ash Noon** 20, **Dusk** 15, **Night** 15. Each region has a hand-tuned lighting preset for each of the four, blended over 60 seconds. Resting lets the player choose the next.

- **Until M5 everything is built at Dusk only.** Lighting presets are data, so that the others can be added.
- Weather: clear ash, heavy ash fall (sight and hearing down 40%), dry lightning (strikes metal armour in the open), and rain only where Demeter has been released.
- **At night:** the **Keres**, spirits who come for the dying, hunt on the roads. Stronger enemies, better rewards. Some people and shops appear only at certain times.

## Small dungeons and field bosses

Three building kits, each made once and used many times with a different idea in each:

| Kit | Feel | Rule that makes it different |
| --- | --- | --- |
| **Family tombs** | Tight painted corridors | The lamp matters. Traps, and the dead lie still until passed |
| **Sea caves** | Wet, natural, echoing | Vertical, with drops and hidden ledges. Crafting materials |
| **Silver mines** | Timber, narrow shafts | Upgrade bronze. Miners resist slashing, and are weak to strikes |

Each takes 8 to 15 minutes and ends in a boss and one real reward. No two may share a layout or a trick. Target: 1 in the demo (a family tomb), 12 in the whole game.

Field bosses, about 10 in the whole game, include Triptolemos (demo), the Nemean Lion, the Hydra of the dry marsh, bronze Talos walking the shore of Crete, the sea-serpent stranded in the trench, and Ladon, the dragon round a dead apple tree.

## Combat additions

- **Answering Blow.** After blocking a hit, a heavy attack started within 0.4 seconds has a 0.30 wind-up, does 160% damage, 55 poise damage, and costs 20 stamina.
- **Falls.** Under 6 m, no harm. From 6 to 16 m, damage rises in a straight line from 0% to 60% of maximum health. Over 20 m kills.
- **Two-handing.** Strength x 1.5 for scaling, up to 99.
- **Pebbles** make a sound 8 m around where they land. Enemies go to look.
- **Tall wheat** cuts the distance at which a crouching player is seen by 60%.
- **Damage types.** Slash, strike, pierce, fire, lightning, shade. Each enemy has a multiplier for each, from 0.5 to 1.5. Demeter and her people burn. The dead shrug off piercing. Bronze things fear strikes and lightning.

## Afflictions

Hits build a hidden-to-visible bar. It drains 5 a second after 2 seconds without a new hit. When full, it triggers and empties. The base limit is 100. Armour type and Vitality raise the player's limit.

| Affliction | When full | Build |
| --- | --- | --- |
| **Venom** | Lose 0.7% of maximum health a second for 60 seconds | Demo |
| **Open Wound** | Lose 12% of maximum health at once (bosses 7%) | Demo |
| **Chill** | Lose 8% at once, then take 15% more damage for 20 seconds. Fire ends it | M5 |
| **Blight** | Venom, twice as strong, and healing is halved | M6 |
| **Sleep** | Small enemies fall asleep. Large ones stagger. The player loses focus | M8 |
| **Frenzy** | Lose 15% health and 30 focus. Works on people only | M8 |
| **Unburied** | Death. Fills only in marked places and from a few enemies | M9 |

## Magic

Two schools, so that two different kinds of magic character exist. Both use a staff or a lamp.

- **Rites** use *Devotion*. Fire, light, healing and protection. Learned at shrines and from priests.
- **Mysteries** use *Cunning*. Night, tricks, venom and curses. Taught by **Hecate**, met only at crossroads, only at night.

Up to 10 spells can be readied at a hearth, starting from 2 slots. Slots come from *wax tablets*. Target: 3 in the demo, 16 by M7, 40 in all.

## Eidola: summoned spirits

An *eidolon* is a phantom image of someone, as in the old poems. The player finds small clay figures left in graves, and can call one near an **offering stone** (every boss gate has one, and some open places).

- One call per rest. Costs focus, never health. One figure or one group at a time.
- They follow, fight and draw attention, using the same enemy code with the side switched.
- Hephaestus fires them harder with *grave clay*, from +0 to +10.
- A boss gains 20% health when one is present.
- First six: Three Farmhands, the Quarry Dog, a Hoplite Pair, the Lampbearer, an Archer from the Wall, and a figure with your own face, found late.

## Growth

**Callings.** On the black sand, choose what was buried with you. That is your calling. There are eight, in `Data/callings.csv`. All of them can become anything. Then choose one **grave gift** from six: Clay Foot, two unspilled wines, a temper stone, a pomegranate seed, five fire pots, or a sealed jar (it holds nothing, until the very end).

**The player is never asked for a name.** They don't know it. Save slots say "No name yet". The only place in the game to type a name is the end of the Guest ending.

**Upgrade costs.**

| To level | Material | How many | Obols |
| --- | --- | --- | --- |
| +1 to +3 | Scrap Bronze | 2, 3, 4 | 300 x level |
| +4 to +6 | Good Bronze | 2, 3, 4 | 500 x level |
| +7 to +9 | Lemnian Bronze | 2, 3, 4 | 800 x level |
| +10 | God-Metal | 1 | 12,000 |

**Pomegranate seeds.** Eat one at any hearth after beating Demeter to take back every level and spend them again. Two in the demo, about 12 in the whole game.

**Crafting.** Unlocked by a pedlar's *wax tablet kit*. Materials are plants, bones, shells and resin gathered in the world. Recipes are found on wax tablets. Craft anywhere outside combat. First recipes are in `Data/recipes.csv`.

## Order of work

1. Combat, gear and the demo come first, exactly as the roadmap says. Everything above depends on one region being great.
2. M5 adds the open-world systems to Eleusis and the land around it, **before** any new region is built, so that every later region is built with them in mind.
3. Each region after that adds its own weapons, spells, dungeons and enemies.

If M5 turns out too large, build in this order: map and travel, Arion, day and night, small dungeons, eidola, crafting, Mysteries, creator, the rest.
