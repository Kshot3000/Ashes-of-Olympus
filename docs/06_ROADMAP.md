# 06 Roadmap

Milestones are in order and have gates, not dates. A milestone is done when every line of its gate is true **and Kshot has played the build and said yes**. Don't start the next one early.

## The honest size of this

The whole game in this plan, with every kind of feature Elden Ring has, is what a large studio would spend years on. The plan is arranged so that each milestone leaves something complete and playable. Milestone 4, one finished region with two bosses, is a real, releasable demo. If the project stops there, it still succeeded.

## M0: The workshop

The tools work before any game exists.

- [ ] Unreal 5.9 project with C++ builds from `scripts/build.sh`
- [ ] `scripts/test.sh` runs one passing test, and is shown to fail on a deliberately broken one
- [ ] `scripts/check.sh`, `shots.sh` and `backup.sh` work, and a backup has been restored once to prove it
- [ ] The model runs on one card and Unreal on the other, at the same time, for an hour
- [ ] Hermes has finished three small tasks unattended, with Kshot checking the results

## M1: The grey box

Combat feels good with plain grey shapes. **This is the most important gate in the project.** Nothing pretty is allowed yet.

- [ ] Move, sprint, jump, camera and lock-on
- [ ] Dodge, stamina, sword attacks, guard, parry, poise, critical hits, all from data
- [ ] Hit-stop, shake, hit sounds and flinches
- [ ] Two enemy types that use attack scoring
- [ ] Hearth, death, dropped obols, healing cup
- [ ] Kshot has fought for 20 minutes and wants to keep going

If the last line fails, stay here. A beautiful game with poor combat is a failed Souls-like.

## M2: The Shore

The first 15 minutes of the game, start to finish, in rough art.

- [ ] Waking to the Last Hearth, playable without instructions
- [ ] Eurynomos, all moves, beaten by Kshot in 3 to 8 tries
- [ ] Tamia, Hephaestus and Kassandra speak from data files
- [ ] Leveling, weapon upgrade, inventory, saves, title screen, options
- [ ] Callings, grave gifts, herms, leaning smoke, storage chest
- [ ] Gear works in rough art: armour slots, shields, tempers, forms, votives, and changing them visibly changes a fight
- [ ] The bot can walk from start to boss
- [ ] A packaged build runs outside the editor

## M3: The look

The Shore at final quality. This settles the art style for the whole game.

- [ ] Master materials with the ash layer, lighting, fog, particles
- [ ] Player, Husk and Eurynomos with final models
- [ ] Every shot passes the ten rules in document 04
- [ ] 60 frames a second at 1440p on one 3090
- [ ] Kshot puts a screenshot beside one from a game they admire, and is happy with ours

## M4: The Ashen Fields, a releasable demo

- [ ] The whole of region 1: 11 places, 5 enemy types, Triptolemos, the Telesterion
- [ ] Demeter, both phases, and bind or release with the region changing
- [ ] Six weapons, three shields, three armour sets, four tempers, six forms, eight votives, three rites, one ember art
- [ ] Every row marked Demo in document 09: stealth, lamp, pedlar, false walls, one family tomb, damage types, Venom and Open Wound, respec
- [ ] Looks: wear the look of, cloth colour, ash, hide helmet
- [ ] Three clearly different builds (heavy, fast, magic) have each beaten Demeter
- [ ] 2 to 4 hours of play. Three people who aren't Kshot have finished it
- [ ] No crash in a full playthrough, and the bot runs overnight cleanly

**Stop and decide.** With Kshot: release a free demo, continue, or change direction. Use what was learned to size M5 and each later region.

## M5: The open country

The open-world systems, added to Eleusis and the land around it **before** any new region is built. Document 09 has the details of each. This is the largest milestone, so break it into the parts below, and have Kshot play after each.

- [ ] **5a** Map shards, markers and fast travel. Land joining the Shore, Eleusis and the road north
- [ ] **5b** Arion: riding, double jump, mounted fighting, winds
- [ ] **5c** Day, night and weather, and the Keres
- [ ] **5d** Three building kits, three more small dungeons, two more field bosses, one Oath Ring
- [ ] **5e** Eidola, story allies and invaders
- [ ] **5f** Crafting, the Krater, bows, paired arms, boss keepsakes
- [ ] **5g** Mysteries and Hecate, Chill, two more tempers
- [ ] **5h** Character creator and mirror, gestures
- [ ] Riding across the whole map holds 60 frames a second with no visible hitch
- [ ] Everything in document 09 marked M5 or earlier is ticked off by Kshot in play

## M6 to M8: The three roads

One region at a time, each to the same gate as M4: the Dry Sea (M6), the Ten-Year Field (M7), the Labyrinth (M8). Each also brings about 5 weapons, 8 spells, 2 armour sets, 3 small dungeons and 2 field bosses. Before each starts, write its full move tables and place list, in the same detail as region 1, and get Kshot's yes.

**If the scope must shrink,** ask Kshot, and suggest cutting in this order: item counts, small dungeons, optional bosses, the moving labyrinth rooms, the size of the armies. Regions 1, 5 and 6 carry the story and can't be cut.

## M9: The House Without Guests

Cerberus, Orpheus and the ledger. Mostly atmosphere, with few new systems.

## M10: Olympus and the endings

Athena, Zeus, Hestia, four endings and New Game Plus. Every ending reached by automated test and by hand. Tartarus, the hidden region, only if Kshot wants it.

## M11: Finish

- [ ] Every row in document 09 is built, or Kshot has agreed to drop it
- [ ] Balance, bugs, performance on weaker cards, controller-only play, languages if wanted
- [ ] Every asset in `tasks/ASSETS.md` has a confirmed licence, and every required credit is on the credits screen. Stand-ins replaced
- [ ] A trademark check on the name *Ashes of Olympus*. None has been done
- [ ] A check that no name, text, map or art resembles Elden Ring's too closely
- [ ] **Kshot makes the repository private**, before the store page or any advertising. Copies made while it was public can't be recalled

## Before selling it

- Steam charges [$100 per game](https://partner.steamgames.com/doc/gettingstarted/appfee). It is the one cost the $0 budget can't avoid on Steam. A free itch.io page is the alternative.
- Steam's form asks about [content made with the help of AI tools](https://partner.steamgames.com/doc/gettingstarted/contentsurvey). This game has it, so answer yes and describe it.
- Read [Epic's agreement](https://www.unrealengine.com/eula/unrealengine) again for royalty and reporting duties at that time.
