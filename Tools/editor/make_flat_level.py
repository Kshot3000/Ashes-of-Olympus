"""Build the Enhanced Input assets and Content/Ashes/L_Flat for M1-12c.

Run inside the editor:
  UnrealEditor-Cmd.exe AshesOfOlympus.uproject -run=pythonscript \\
      -script=Tools/editor/make_flat_level.py -unattended -nullrhi

Creates /Game/Ashes/Input/IA_Move, IA_Look, IA_Sprint, IA_Jump,
IA_Crouch and IMC_Default (the paths AAshPlayerCharacter loads by
default), then a
flat level with a ground plane, a sun, a PlayerStart and an
AAshPlayerCharacter. The level's World Settings GameMode Override is
AAshGameMode, so Play spawns the player character. Idempotent: existing
assets are reloaded and rebuilt, an existing level is emptied and
rebuilt. Prints MAKE_FLAT_OK plus a mapping table only when the
loaded IMC confirms every binding (load_asset is cache-backed, so
on-disk truth needs a fresh editor process; see the run that
added IA_Crouch); otherwise it raises.
"""
import unreal

INPUT_DIR = "/Game/Ashes/Input"
LEVEL_PATH = "/Game/Ashes/L_Flat"
PLANE = "/Engine/BasicShapes/Plane"
AXIS2D = unreal.InputActionValueType.AXIS2D
BOOLEAN = unreal.InputActionValueType.BOOLEAN

# (action, key_name, modifiers) -- document 02 controls. Modifier tuples
# are ("swizzle", order) or ("negate",). Move is (right, forward):
# W/S go to the Y axis (swizzled), A negates X. Look: right stick up is
# +1 on Y, so negate it (C++ pitches by -Input.Y, mouse up is already
# -1 on MouseY and needs no negate).
BINDINGS = [
    ("IA_Move", "W", (("swizzle", unreal.InputAxisSwizzle.YXZ),)),
    ("IA_Move", "S", (("swizzle", unreal.InputAxisSwizzle.YXZ), ("negate",))),
    ("IA_Move", "D", ()),
    ("IA_Move", "A", (("negate",),)),
    ("IA_Move", "Gamepad_LeftX", ()),
    ("IA_Move", "Gamepad_LeftY", ()),
    ("IA_Look", "MouseX", ()),
    ("IA_Look", "MouseY", ()),
    ("IA_Look", "Gamepad_RightX", ()),
    ("IA_Look", "Gamepad_RightY", (("negate",),)),
    ("IA_Sprint", "Space", ()),
    ("IA_Sprint", "Gamepad_FaceButton_Right", ()),
    ("IA_Jump", "F", ()),
    ("IA_Jump", "Gamepad_FaceButton_Bottom", ()),
    # L3 is Gamepad_LeftThumbstick in the 5.9 InputCore key list.
    ("IA_Crouch", "C", ()),
    ("IA_Crouch", "Gamepad_LeftThumbstick", ()),
]

ACTIONS = {
    "IA_Move": AXIS2D,
    "IA_Look": AXIS2D,
    "IA_Sprint": BOOLEAN,
    "IA_Jump": BOOLEAN,
    "IA_Crouch": BOOLEAN,
}


def make_key(name):
    key = unreal.Key()
    key.set_editor_property("key_name", name)
    return key


def get_or_create(name, cls):
    path = f"{INPUT_DIR}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    unreal.EditorAssetLibrary.make_directory(INPUT_DIR)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, INPUT_DIR, cls, unreal.DataAssetFactory())
    if asset is None:
        raise RuntimeError(f"create_asset returned None for {path}")
    return asset


def save_asset(asset, path):
    # save_asset(path) defaults to bOnlyIfIsDirty=True, and the
    # Python set_editor_property edits below do not mark the
    # package dirty, so the save silently did nothing on rebuild
    # (the on-disk IMC kept the old bindings while the in-memory
    # copy verified fine). Save the loaded object, dirty or not,
    # and fail loudly if it did not go through.
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, False):
        raise RuntimeError(f"save_loaded_asset failed for {path}")


def build_actions():
    actions = {}
    for name, value_type in ACTIONS.items():
        action = get_or_create(name, unreal.InputAction)
        action.set_editor_property("value_type", value_type)
        save_asset(action, f"{INPUT_DIR}/{name}")
        actions[name] = action
    return actions


def make_modifier(spec):
    kind = spec[0]
    if kind == "swizzle":
        mod = unreal.InputModifierSwizzleAxis()
        mod.set_editor_property("order", spec[1])
        return mod
    if kind == "negate":
        return unreal.InputModifierNegate()
    raise ValueError(f"unknown modifier spec {spec!r}")


def build_mapping_context(actions):
    imc = get_or_create("IMC_Default", unreal.InputMappingContext)
    if imc.get_editor_property("default_key_mappings").get_editor_property("mappings"):
        imc.unmap_all()
    for action_name, key_name, _mods in BINDINGS:
        imc.map_key(actions[action_name], make_key(key_name))
    # map_key returns a copy, so attach modifiers by copying each
    # mapping out of the array, editing it, and assigning it back --
    # editing maps[i] in place raises (temporary value).
    data = imc.get_editor_property("default_key_mappings")
    mappings = data.get_editor_property("mappings")
    wanted = {(name, key): mods for name, key, mods in BINDINGS}
    for index, mapping in enumerate(mappings):
        action_name = mapping.get_editor_property("action").get_name()
        key_name = str(mapping.get_editor_property("key").get_editor_property("key_name"))
        mods = wanted[(action_name, key_name)]
        if mods:
            item = mappings[index]
            item.set_editor_property("modifiers", [make_modifier(m) for m in mods])
            mappings[index] = item
    data.set_editor_property("mappings", mappings)
    imc.set_editor_property("default_key_mappings", data)
    save_asset(imc, f"{INPUT_DIR}/IMC_Default")
    return imc


def verify_mapping_context():
    imc = unreal.load_asset(f"{INPUT_DIR}/IMC_Default")
    mappings = imc.get_editor_property("default_key_mappings").get_editor_property("mappings")
    if len(mappings) != len(BINDINGS):
        raise RuntimeError(f"expected {len(BINDINGS)} mappings, got {len(mappings)}")
    seen = {}
    for mapping in mappings:
        action_name = mapping.get_editor_property("action").get_name()
        key_name = str(mapping.get_editor_property("key").get_editor_property("key_name"))
        mods = tuple(
            (m.get_class().get_name(),
             str(m.get_editor_property("order")) if m.get_class().get_name() == "InputModifierSwizzleAxis" else "")
            for m in mapping.get_editor_property("modifiers"))
        seen[(action_name, key_name)] = mods
        unreal.log(f"MAKE_FLAT_BINDING {action_name} {key_name} {mods}")
    for action_name, key_name, mods in BINDINGS:
        if (action_name, key_name) not in seen:
            raise RuntimeError(f"missing binding {action_name} / {key_name}")
        expected = tuple(
            ("InputModifierSwizzleAxis", str(m[1])) if m[0] == "swizzle"
            else ("InputModifierNegate", "") for m in mods)
        if seen[(action_name, key_name)] != expected:
            raise RuntimeError(
                f"modifiers for {action_name} / {key_name}: "
                f"expected {expected}, got {seen[(action_name, key_name)]}")
    for name, value_type in ACTIONS.items():
        action = unreal.load_asset(f"{INPUT_DIR}/{name}")
        if action.get_editor_property("value_type") != value_type:
            raise RuntimeError(f"{name} has wrong value_type")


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


def build_level(actions, imc):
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
        print("MAKE_FLAT_LIGHT_MOBILITY", exc)

    spawn(unreal.PlayerStart, "PlayerStart", (0, 0, 100))

    player = spawn(unreal.AshPlayerCharacter, "Player", (0, 0, 120))
    # Belt and braces: the character also loads these by path when
    # unassigned, but assigning them here makes the level self-evident.
    player.set_editor_property("default_mapping_context", imc)
    player.set_editor_property("move_action", actions["IA_Move"])
    player.set_editor_property("look_action", actions["IA_Look"])
    player.set_editor_property("sprint_action", actions["IA_Sprint"])
    player.set_editor_property("jump_action", actions["IA_Jump"])
    player.set_editor_property("crouch_action", actions["IA_Crouch"])

    world_settings = unreal.EditorLevelLibrary.get_editor_world().get_world_settings()
    world_settings.set_editor_property(
        "default_game_mode", unreal.load_class(None, "/Script/AshesOfOlympus.AshGameMode"))

    unreal.EditorLevelLibrary.save_current_level()
    labels = sorted(a.get_actor_label()
                    for a in unreal.EditorLevelLibrary.get_all_level_actors())
    unreal.log(f"MAKE_FLAT_LEVEL_ACTORS {labels}")
    for required in ("Ground", "Sun", "PlayerStart", "Player"):
        if required not in labels:
            raise RuntimeError(f"{required} missing from {LEVEL_PATH}")


def main():
    actions = build_actions()
    build_mapping_context(actions)
    verify_mapping_context()
    build_level(actions, unreal.load_asset(f"{INPUT_DIR}/IMC_Default"))
    unreal.log(f"MAKE_FLAT_OK {LEVEL_PATH}")


if __name__ == "__main__":
    main()
