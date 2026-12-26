"""Build /Game/Ashes/L_Enemies: a grey-shape enemy field (M1-19).

Ground, sun, PlayerStart, and five AAshEnemyCharacter capsules
-- three Shore Husks and two Coin-Eaters -- each configured
from its Data/enemies.csv row (stats, defence, capsule
silhouette) through ConfigureFromRow. Moves are assigned by
the AI side from Data/moves.csv at runtime; this level only
places the grey shapes. Idempotent: an existing level is
loaded and its actors destroyed before rebuilding.

Run headless, e.g.:
    UnrealEditor-Cmd.exe AshesOfOlympus.uproject -nullrhi \
        -ExecutePythonScript=Tools/editor/make_enemies_level.py
"""
import csv
import os

import unreal

LEVEL_PATH = "/Game/Ashes/L_Enemies"
PLANE = "/Engine/BasicShapes/Plane"

# (label, enemies.csv Id, location)
ENEMIES = (
    ("Husk_1", "E_ShoreHusk", (300, -300, 120)),
    ("Husk_2", "E_ShoreHusk", (300, 0, 120)),
    ("Husk_3", "E_ShoreHusk", (300, 300, 120)),
    ("Coin_1", "E_CoinEater", (600, -200, 120)),
    ("Coin_2", "E_CoinEater", (600, 200, 120)),
)


def spawn(cls, name, location, rotation=None):
    pitch, yaw, roll = rotation or (0, 0, 0)
    rotator = unreal.Rotator(pitch=pitch, yaw=yaw, roll=roll)
    world = unreal.EditorLevelLibrary.get_editor_world()
    try:
        actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
            cls, unreal.Vector(*location), rotator)
    except AttributeError:
        actor = world.spawn_actor_from_class(
            cls, unreal.Vector(*location), rotator)
    actor.set_actor_label(name)
    return actor


def load_enemy_rows():
    """Read Data/enemies.csv with plain csv (no engine types)."""
    path = os.path.join(unreal.Paths.project_dir(), "Data", "enemies.csv")
    with open(path, newline="", encoding="utf-8") as handle:
        return {row["Id"]: row for row in csv.DictReader(handle)}


def make_row_struct(row):
    struct = unreal.AshEnemyRow()
    struct.set_editor_property("id", unreal.Name(row["Id"]))
    struct.set_editor_property("name", row["Name"])
    struct.set_editor_property("region", row["Region"])
    struct.set_editor_property("type", row["Type"])
    for field, csv_field in (
            ("hp", "HP"), ("defence", "Defence"), ("poise", "Poise"),
            ("hit_damage", "HitDamage"), ("obols", "Obols"),
            ("expected_level", "ExpectedLevel"),
            ("expected_upgrade", "ExpectedUpgrade"),
            ("min_hits", "MinHits"), ("max_hits", "MaxHits")):
        struct.set_editor_property(field, int(row[csv_field]))
    return struct


def build_level(rows):
    if unreal.EditorAssetLibrary.does_asset_exist(LEVEL_PATH):
        unreal.EditorLevelLibrary.load_level(LEVEL_PATH)
        for actor in unreal.EditorLevelLibrary.get_all_level_actors():
            unreal.EditorLevelLibrary.destroy_actor(actor)
    else:
        unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).new_level(LEVEL_PATH)

    ground = spawn(unreal.StaticMeshActor, "Ground", (0, 0, 0))
    ground.static_mesh_component.set_editor_property(
        "static_mesh", unreal.load_asset(PLANE))
    ground.set_actor_scale3d(unreal.Vector(20, 20, 1))

    sun = spawn(unreal.DirectionalLight, "Sun", (0, 0, 500), (-45, 45, 0))
    sun.light_component.set_editor_property("intensity", 5.0)
    try:
        sun.light_component.set_editor_property(
            "light_mobility", unreal.LightMovable.MOVABLE)
    except Exception as exc:
        print("MAKE_ENEMIES_LIGHT_MOBILITY", exc)

    spawn(unreal.PlayerStart, "PlayerStart", (0, 0, 100))

    enemy_cls = unreal.load_class(
        None, "/Script/AshesOfOlympus.AshEnemyCharacter")
    for label, row_id, location in ENEMIES:
        if row_id not in rows:
            raise RuntimeError(f"{row_id} missing from Data/enemies.csv")
        enemy = spawn(enemy_cls, label, location, (0, -90, 0))
        enemy.configure_from_row(make_row_struct(rows[row_id]))
        capsule = enemy.capsule_component
        unreal.log(
            f"MAKE_ENEMIES {label} {row_id} "
            f"capsule_radius={capsule.get_unscaled_capsule_radius()} "
            f"capsule_half_height={capsule.get_unscaled_capsule_half_height()}")

    world_settings = unreal.EditorLevelLibrary.get_editor_world().get_world_settings()
    world_settings.set_editor_property(
        "default_game_mode", unreal.load_class(None, "/Script/AshesOfOlympus.AshGameMode"))

    unreal.EditorLevelLibrary.save_current_level()
    labels = sorted(a.get_actor_label()
                    for a in unreal.EditorLevelLibrary.get_all_level_actors())
    unreal.log(f"MAKE_ENEMIES_LEVEL_ACTORS {labels}")
    for required in ("Ground", "Sun", "PlayerStart",
                     "Husk_1", "Husk_2", "Husk_3", "Coin_1", "Coin_2"):
        if required not in labels:
            raise RuntimeError(f"{required} missing from {LEVEL_PATH}")


def main():
    build_level(load_enemy_rows())
    unreal.log(f"MAKE_ENEMIES_OK {LEVEL_PATH}")


if __name__ == "__main__":
    main()
