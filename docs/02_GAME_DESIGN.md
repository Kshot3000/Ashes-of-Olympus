# 02 Game Design

Numbers here are starting values. They live in `Data/*.csv`, and the CSV wins if the two ever disagree. Change numbers in the CSV, never in C++.

## The game in one paragraph

A single-player, third-person action RPG for PC. You explore ruined Greek regions, fight slow, readable, punishing melee duels, lose your coins when you die, and come back stronger. It has the same kinds of features as Elden Ring, listed one by one in [09_FEATURES.md](09_FEATURES.md): stamina, dodge timing, boss patterns, hidden shortcuts, and story told through places and items. What is different is the **bind or release** choice after each great god, which changes both your powers and the region around you.

## Pillars

Use these to settle any design question the documents don't answer.

1. **Every hit is fair.** The player could have seen it coming. No attack lands without a visible wind-up of at least 0.4 seconds.
2. **Weight.** Attacks commit you. Hits stop time for an instant. Big things feel big.
3. **The place tells the story.** If a line of dialogue could be a prop instead, make it a prop.
4. **Hospitality.** Safety is always a fire, bread and someone saying "sit down". It is the only warm light in the game.
5. **Small and finished beats large and rough.** One excellent region is worth more than seven poor ones.

## The loop

1. Leave a hearth with full health and a full flask.
2. Explore, fight, and collect obols and items.
3. Die and drop all obols where you fell, or reach the next hearth.
4. Spend obols on levels, or take materials to Hephaestus.
5. Find the shortcut back, learn the boss, beat the boss.
6. Bind or release. The region changes, and the next road opens.

Dying: you wake at the last hearth, ordinary enemies return, and your obols wait at your death spot. If you die again before you collect them, they're gone. Bosses, opened shortcuts and picked-up items never reset.

## Controls

| Action | Gamepad | Keyboard and mouse |
| --- | --- | --- |
| Move / camera | Left stick / right stick | WASD / mouse |
| Light attack | R1 | Left mouse |
| Heavy attack (hold to charge) | R2 | Shift + left mouse |
| Guard | L1 | Right mouse |
| Parry or weapon form | L2 | Q |
| Dodge (tap) / sprint (hold) | B / circle | Space |
| Jump | A / cross | F |
| Use item | X / square | R |
| Interact | Y / triangle | E |
| Lock on / switch target | R3 / flick right stick | Middle mouse / wheel |
| Swap weapon / item | D-pad | 1 to 4 |
| Two-hand weapon | Hold Y + R1 | Hold E + left mouse |
| Crouch | L3 | C |
| Call Arion (from M5) | Hold D-pad down | H |
| Map (from M5) | Select / touchpad | M |
| Pause and menu | Start | Esc |

All bindings can be remapped. Gamepad is the design target.

## Combat rules

All times are in seconds. Logic runs from these times, and animations are speed-adjusted to match them, so combat can be tested with no graphics running.

### Dodge

| Value | Light load | Medium load | Heavy load |
| --- | --- | --- | --- |
| Equip load | under 30% | 30% to 70% | over 70% |
| Total length | 0.65 | 0.70 | 0.95 |
| Invulnerable from / to | 0.03 / 0.45 | 0.03 / 0.40 | 0.05 / 0.30 |
| Distance | 4.5 m | 4.0 m | 2.8 m |
| Stamina | 15 | 18 | 24 |

### Attacks

An attack has four numbers: wind-up, active, recovery, and cancel point. After the cancel point, a buffered dodge or next attack may start. Input is buffered for 0.35 seconds. Facing can turn during wind-up only, at 360 degrees a second for the player.

| Attack | Wind-up | Active | Recovery | Cancel at | Damage | Poise damage | Stamina |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Sword light 1 | 0.35 | 0.12 | 0.45 | 0.60 | 100% | 20 | 14 |
| Sword light 2 | 0.28 | 0.12 | 0.45 | 0.53 | 105% | 20 | 14 |
| Sword light 3 | 0.40 | 0.14 | 0.60 | 0.80 | 120% | 26 | 16 |
| Sword heavy | 0.55 | 0.14 | 0.65 | 0.95 | 150% | 38 | 22 |
| Sword heavy, charged | 1.15 | 0.16 | 0.70 | 1.60 | 230% | 65 | 30 |
| Running attack | 0.32 | 0.14 | 0.60 | 0.80 | 115% | 24 | 18 |
| Jump attack | in air | 0.18 | 0.55 | on landing +0.35 | 140% | 40 | 20 |

Other weapons multiply these times. See `Data/weapons.csv`.

### Guard, parry, poise

- **Guard** blocks a front arc of 120 degrees. Physical damage taken is reduced by the shield's guard value. Stamina lost = incoming poise damage x 0.9 / the shield's guard strength. At zero stamina the guard breaks, and you stagger for 1.2 seconds.
- **Parry** is active from 0.08 to 0.24 seconds. Success staggers the attacker for 2.5 seconds, open to a critical hit. Bosses take three parries. God bosses' weapons can be parried, but their magic can't.
- **Poise.** Every enemy has a poise pool. It refills after 6 seconds without a hit. At zero, normal enemies stagger for 1.0 seconds, and bosses kneel for 3.0 seconds, open to a critical hit.
- **Critical hit** does 300% weapon damage. The player can't be hurt while it plays.
- **Answering Blow** (a counter after blocking), falls, two-handing, damage types and afflictions are in [09_FEATURES.md](09_FEATURES.md).
- **Backstab**: within 1.5 m and 45 degrees behind an unaware enemy, 250%.

### Feel

These matter as much as the numbers. Build them in the first combat milestone, not at the end.

- **Hit-stop:** 0.05 seconds on a light hit, 0.09 heavy, 0.14 critical. It applies to the attacker and the target only.
- **Camera shake:** small on heavy hits, large on boss slams. A slider in the options turns it off.
- **Every hit** makes a sound, a spark or ash burst, and a flinch, even when it doesn't stagger.
- **Rumble** follows hit-stop.
- **Lock-on** holds up to 25 m, drops after 1.5 seconds without line of sight, and frames large bosses by the chest.

### Stamina

Base 100. Regenerates 45 a second after a 0.5 second delay (15 a second while guarding). Sprint costs 12 a second in combat and nothing outside it. An action can start with any stamina above zero, and it may push the pool to zero but not below.

## Stats and levels

Six stats. The base is 10 in each, which is level 10, and each point above or below that moves the level by one. A calling sets the starting spread (`Data/callings.csv`). No stat starts below 8.

| Stat | Gives |
| --- | --- |
| Vitality | Health |
| Endurance | Stamina and equip load |
| Strength | Damage with heavy weapons, and guard strength |
| Skill | Damage with fast weapons, and critical damage |
| Devotion | Power of rites (fire, light, healing), and the focus pool |
| Cunning | Power of mysteries (night, curses), affliction build-up, and finding items |

Formulas, which must be unit tested:

- **Health** = 400 + 20 x (Vitality - 10) up to 40, then +10 a point to 60, then +4 a point.
- **Stamina** = 100 + 2 x (Endurance - 10) up to 40, then +1 a point, to a maximum of 190.
- **Equip load** = 45 + 1.5 x (Endurance - 10).
- **Focus** = 60 + 3 x (the higher of Devotion and Cunning - 10), to a maximum of 220.
- **Obols for the next level** at level L = round(0.02 L^3 + 3 L^2 + 100 L - 500). That is 820 at level 10, 14,500 at level 50.
- **Affliction build-up** = the weapon's value x (1 + 0.5 x S(Cunning)).
- **Scaling curve** S(stat): 0 at 10 or below, 0.60 at 40, 0.85 at 60, 1.00 at 99, straight lines between.
- **Attack** A = Base x (1 + 0.08 x UpgradeLevel) + Base x (StrScale x S(Strength) + SkillScale x S(Skill) + DevScale x S(Devotion) + CunScale x S(Cunning)). Tempers change these inputs: see `08_GEAR.md`.
- **Damage** = A x MoveMultiplier x A / (A + Defence), then reduced by elemental resistance. Minimum 1.

Weapons upgrade from +0 to +10.

## Gear

Weapons, shields, tempers, forms (weapon skills), armour, votives (charms) and looks are in [08_GEAR.md](08_GEAR.md).

## Healing and items

- **The Kylix** is the drinking cup. It starts with 4 sips and reaches 14. At a hearth, split them between wine (health) and honey (focus). Honey restores 40% of maximum focus plus 20. A sip takes 1.3 seconds, heals at 0.8 seconds, restores 45% of maximum health plus 60, and you can walk slowly while drinking.
- Cup upgrades are found in the world as *unspilled wine*.
- Four quick slots: throwing knives, fire pots, antidotes, whetstones and similar.

## Rites and ember arts

Rites are the first of two schools of magic, learned from shrines. They cost focus. The second school, and the numbers planned for the whole game, are in document 09. Three rites are in the demo:

| Rite | Focus | Effect |
| --- | --- | --- |
| Handful of Embers | 12 | A short cone of fire, 0.6 wind-up |
| Lamp for the Dead | 18 | A light that slows hollow enemies within 6 m for 8 seconds |
| Libation | 30 | Pour out a healing pool. Heals anyone standing in it, enemies too |

**Ember arts** come only from binding a god. One is equipped at a time. It charges as you deal damage.

## Bind or release

After each great god falls, the player picks up the ember, and the screen offers two actions with no explanation beyond the god's own last words. The choice can't be undone in that playthrough.

| God | Bind: ember art | Release: gift | Release: the region changes |
| --- | --- | --- | --- |
| Demeter | **Famine**: 8 second field, enemies within 7 m lose stamina and poise and you regain health as you hit | **Seed**: the Kylix heals 15% more | Rain falls. Green shoots appear. Planted enemies are gone from the fields, and two buried paths open |
| Poseidon | **Undertow**: drags everything in 12 m to you, then a wave throws it back | **Tide**: stamina delay drops from 0.5 to 0.35 | The sea returns. Low paths flood, wrecks float, and new decks can be reached |
| Ares | **Ten Thousand Spears**: spears rise in a line, very high poise damage | **Armistice**: first hit after leaving a fight does 25% more | The battle stops. The plain is empty and quiet. Myrine is gone |
| Dionysus | **Revel**: enemies within 10 m attack each other for 10 seconds | **Thirteenth Chair**: one extra Kylix sip at every hearth | The music stops. The labyrinth's doors stay open |

Binding must be tempting. Ember arts are the strongest abilities in the game. Releasing is quieter, and better for the world.

## Enemies: shared rules

- An enemy picks an attack by scoring each one on distance, angle, cooldown and what it did last, then choosing at random among the best three. No enemy repeats an attack three times running.
- At most two enemies attack at once. The rest circle.
- Enemies notice by sight (cone of 100 degrees, 18 m) and sound (sprinting 12 m, walking 5 m, crouching 1.5 m). They give up after 8 seconds without contact or 40 m from home.
- Every attack must have a distinct silhouette in its wind-up. A person looking at a still frame should be able to name the attack.

## Difficulty targets

- A new player beats the tutorial boss in 3 to 8 tries, and Demeter in 5 to 15.
- An ordinary enemy kills a careless player in light armour in 4 to 6 hits, and a boss in 3 to 5. Heavy armour adds one or two hits, never more.
- `scripts/balance_check.py` prints how many hits each enemy takes at its expected player level. Keep it inside the target range in `enemies.csv`.

## Options and accessibility

Ship these in the first playable, not after: full remapping, subtitles with size and background, camera shake slider, hold or toggle for sprint and guard, colour-blind-safe status colours, brightness calibration, separate volume sliders, a 30, 60 or unlimited frame rate choice, and an offline pause that really pauses.
