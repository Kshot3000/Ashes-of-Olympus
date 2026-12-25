# 08 Gear and Customization

The player builds a character the way they do in Elden Ring: choose weapons, change how a weapon scales, swap its skill, mix armour pieces, wear charms, and look the way they like. Numbers live in `Data/`. If a CSV and this document disagree, the CSV wins.

## What can be changed

| Part | Slots | Changed where | Data |
| --- | --- | --- | --- |
| Weapons and shields | 2 right hand, 2 left hand | Any time, in the menu | `weapons.csv`, `shields.csv` |
| Weapon level | +0 to +10 | Hephaestus | document 02 |
| **Temper**: which stat a weapon favours | 1 per weapon | Hephaestus | `tempers.csv` |
| **Form**: the weapon's skill, on the parry-or-art button | 1 per weapon | Any hearth | `forms.csv` |
| Armour | Head, chest, hands, legs | Any time, in the menu | `armor.csv` |
| **Votives**: charms with one effect each | 1 at the start, up to 4 | Any hearth | `votives.csv` |
| Ember art | 1 | Any hearth | document 02 |
| Looks | Appearance of each armour slot, cloth colour, ash | Any hearth | below |

Changing armour or weapons in the menu does not pause a fight. Weapon swaps between the two slots take 0.5 seconds.

## How much to make

Elden Ring has hundreds of items. We can't match that number with one builder and no budget. We can match the number of *choices*, because the parts combine. In the demo, 6 weapons x 4 tempers x several forms already gives over 50 ways to fight.

| | Demo (M4) | Whole game |
| --- | --- | --- |
| Weapons | 6 | about 25 |
| Shields | 3 | about 8 |
| Armour sets, 4 pieces each | 3 | about 10 |
| Forms | 6 | about 20 |
| Votives | 8 | about 30 |
| Tempers | 4 | 6 |

Every item must change how someone plays, or how they look, in a way they'd notice. No items that are only +2% better.

## Weapons: tempers

A temper changes a weapon's scaling. Four are in the demo. *Bitter* (cunning and afflictions) and *Storm* (lightning) come in M5. It costs 500 obols and a *temper stone* found in the world. Changing back is free. The formula in document 02 adds up four stats, each multiplied by its own scaling:

**Attack** A = Base' x (1 + 0.08 x UpgradeLevel) + Base' x (Str' x S(Strength) + Skill' x S(Skill) + Dev' x S(Devotion) + Cun' x S(Cunning))

where the values marked ' are the weapon's own numbers after the temper: Base' = Base x BaseMult, and each scaling = weapon value x its Mult + its Add.

| Temper | For | Effect |
| --- | --- | --- |
| Plain | Early game, mixed stats | No change |
| Heavy | Strength builds | Much more strength scaling, little skill scaling |
| Keen | Skill builds | The reverse |
| Devout | Magic builds | Adds devotion scaling. Damage counts as fire |

## Weapons: forms

A form is a taught fighting technique. Learn it once, and it can go on any weapon of the classes it lists. It is used with L2 and costs focus. **Turning Hand** is the ordinary parry, costs nothing, and every shield has it built in.

Which L2 action happens: if a shield is in the left hand and the weapon isn't two-handed, L2 is the parry. Otherwise L2 is the weapon's form. The interface always shows which one is active.

| Form | Weapons | What it does |
| --- | --- | --- |
| Turning Hand | all but hammers and staffs | Parry |
| Phalanx Step | sword, spear | A guarded step forward into a thrust |
| Gleaner's Round | twinblades, axe | A spin that hits twice, all round |
| Quarry Breaker | hammer, axe | An overhead slam with a small shock ring. Can't be interrupted |
| Ash Step | sword, twinblades, spear | A long, low dash that passes through attacks |
| Lamplighter | staff, sword | Sets the weapon alight for 30 seconds |

## Armour

Three things matter: **protection**, **poise** and **weight**. They trade against each other.

- **Protection.** Each piece has a protection percentage. Damage taken is multiplied by (1 - protection) for each piece in turn.
- **Poise.** The four pieces' poise values are added together. A hit makes the player stagger only if its poise damage is higher than the player's poise. During the wind-up and active time of a heavy attack, poise counts as 1.5 times higher.
- **Weight.** Adds to weapons and shields. The total against equip load decides which dodge you get (document 02).
- There is no set bonus. Mixing pieces is meant to be a good choice.
- Armour doesn't level up. That keeps the first set useful to the end.

| Set | Type | Protection, whole set | Poise | Weight | Where |
| --- | --- | --- | --- | --- | --- |
| Shroud | Light | about 8% | 6 | 6.0 | Worn at the start |
| Sacred Way Bronze | Medium | about 18% | 26 | 16.0 | Pieces along the Sacred Way |
| Ploughman's Plate | Heavy | about 28% | 56 | 30.0 | Triptolemos, and the Quarry |

Later sets, one or two a region: Drowned Netmaker, Ten-Year Veteran, Myrine's Leathers, Labyrinth Mason, Reveller's Gilt, House Steward, Olympian Guard.

## Shields

| Shield | Protection while guarding | Guard strength | Weight |
| --- | --- | --- | --- |
| Wicker Pelta | 65% | 0.80 | 2.5 |
| Bronze Aspis | 100% | 1.00 | 6.0 |
| Threshing Door | 100% | 1.45 | 12.0 |

Stamina lost when guarding = incoming poise damage x 0.9 / guard strength. Guarding with a weapon alone protects 45%, with a guard strength of 0.6.

## Votives

Small offerings the dead never delivered. Each has one clear effect and a small drawback or condition where it is strong. The first slot is open from the start. The others open after Demeter, after the second road, and after the ledger. You can't wear two of the same.

The eight for the demo are in `votives.csv`. All effects are built from a short list of effect keys, so that a new votive is a new row and not new code:

`StaminaMax`, `FocusMax`, `EquipLoadMult`, `HealMult`, `ObolMult`, `CritMult`, `DamageMultAtFullHealth`, `DamageMultLowHealth`, `FocusOnKill`, `FallDamageMult`.

Mults multiply. Flat bonuses add. Flat bonuses apply first.

## Looks

- **Wear the look of.** At a hearth, any armour slot can show another piece you own while keeping its own numbers. It's only a mesh change, it's cheap, and players love it.
- **Cloth colour.** Each armour piece has one tintable cloth part. Twelve dyes are found in the world. They all come from the muted palette in document 04. No bright orange, gold or green, because those colours carry meaning.
- **Ash.** A slider for how ash-covered the character is, using the ash layer in the master material.
- **Hide helmet.** Always an option.

## Character creator

Kshot asked for this on 25 December 2026, with face, hair and body options, **after the demo**. It is built in M5. A mirror at the Last Hearth lets the player change everything later.

- **Face:** 8 starting faces and 12 sliders (brow, eyes, nose, cheeks, jaw, mouth, age and so on), as morph targets on one head mesh. Skin tone, scars and eye colour are material settings.
- **Hair and beard:** 10 hair styles and 5 beards, any natural colour, plus ash grey.
- **Body:** three sliders for height, breadth and muscle, made by scaling bones. Armour follows the same skeleton, so it fits by itself and nothing has to be made twice. Collision size, reach and speed never change.
- **Voice:** four sets of breaths and grunts.
- **No name field.** The character doesn't know their name. See document 09.

**Leave room for it now.** These four rules cost almost nothing today and would be expensive to add later:

1. The head is its own mesh, separate from the body, from the first real player model.
2. Hair is its own mesh. Every helmet says whether it hides hair, beard or both.
3. All looks live in one `FAshAppearance` struct in the save file, even while it has only default values.
4. Never bake skin colour into a texture.

## Building it

| Class | Job |
| --- | --- |
| `UAshEquipmentComponent` | What is in each slot. Works out one `FAshLoadout` whenever something changes |
| `FAshLoadout` | Plain numbers: attack, protection, poise, weight, load class, active effects. Combat reads only this |
| `UAshLoadoutMath` | Pure functions from equipped rows to `FAshLoadout`. Fully testable with graphics off |
| `UAshAppearanceComponent` | Turns slots and looks into visible meshes. Never affects numbers |

- Each owned item is a record: item ID, a unique number, upgrade level, temper, form. Saves store those records, not the results.
- Armour pieces are separate skeletal meshes on the same skeleton, following the body mesh's pose. Each piece lists which body sections to hide, so that skin doesn't poke through.
- Fit every piece to **one** body. From M5, also check it at the smallest and largest body settings. Test each new piece in five poses: standing, dodge, heavy wind-up, guard, seated.
- **Free armour is scarce**, as document 04 says. Make one good helmet, breastplate, bracer and greave in Blender, then build variants by changing trim, damage and material. Three sets can share those shapes.
- Grey blocks are fine until M3. The numbers come first.

## Screens

1. **Equipment.** Character on the right, slots on the left, and changes to every number shown before you confirm: green for better, red for worse, plus an arrow so that colour isn't the only sign.
2. **Hearth: Forms and Votives.**
3. **Hearth: Looks.**
4. **Hephaestus: Strengthen, Temper.**

Every item shows its name, its numbers and its description from `Data/text/items_act1.csv`. All four screens work by gamepad alone.
