"""Build Content/Ashes/L_Shots: a flat plane, two cubes, and two SHOT_ cameras.

Run inside the editor:
  UnrealEditor-Cmd.exe AshesOfOlympus.uproject -run=pythonscript \
      -script=Tools/editor/make_shots_level.py -unattended -graphicsadapter=1
Idempotent: an existing L_Shots is loaded and its SHOT_ actors rebuilt.
"""
import unreal

LEVEL_PATH = "/Game/Ashes/L_Shots"
PLANE = "/Engine/BasicShapes/Plane"
CUBE = "/Engine/BasicShapes/Cube"

# Single source of truth for SHOT_ cameras: (location, rotation) in cm/degrees.
# Tools/editor/capture_shots_mcp.py parses this table to frame each shot.
CAMERAS = {
    "SHOT_A": ((0, -600, 150), (-14.0, 90.0, 0.0)),    # front, aimed at the cube
    "SHOT_B": ((500, -500, 600), (-40.3, 135.0, 0.0)),  # high and to the side
}


def spawn(cls, name, location, rotation=None):
    world = unreal.EditorLevelLibrary.get_editor_world()
    try:
        actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
            cls, unreal.Vector(*location),
            unreal.Rotator(*(rotation or (0, 0, 0))))
    except AttributeError:
        actor = world.spawn_actor_from_class(
            cls, unreal.Vector(*location),
            unreal.Rotator(*(rotation or (0, 0, 0))))
    actor.set_actor_label(name)
    return actor


def set_mesh(actor, path):
    mesh = unreal.load_asset(path)
    actor.static_mesh_component.set_editor_property("static_mesh", mesh)


def main():
    if unreal.EditorAssetLibrary.does_asset_exist(LEVEL_PATH):
        unreal.EditorLevelLibrary.load_level(LEVEL_PATH)
        for actor in unreal.EditorLevelLibrary.get_all_level_actors():
            if actor.get_actor_label().startswith("SHOT_"):
                unreal.EditorLevelLibrary.destroy_actor(actor)
    else:
        unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).new_level(LEVEL_PATH)

    ground = spawn(unreal.StaticMeshActor, "Ground", (0, 0, 0))
    set_mesh(ground, PLANE)
    ground.set_actor_scale3d(unreal.Vector(10, 10, 1))

    cube = spawn(unreal.StaticMeshActor, "SubjectCube", (0, 0, 50))
    set_mesh(cube, CUBE)
    cube.set_actor_scale3d(unreal.Vector(2, 2, 2))

    light = spawn(unreal.DirectionalLight, "Sun", (0, 0, 500), (-45, 45, 0))
    light.light_component.set_editor_property("intensity", 5.0)
    try:
        light.light_component.set_editor_property(
            "light_mobility", unreal.LightMovable.MOVABLE)
    except Exception as exc:
        print("SHOT_LIGHT_MOBILITY", exc)

    lamp = spawn(unreal.PointLight, "Lamp", (0, -250, 200))
    lamp.light_component.set_editor_property("intensity", 3000.0)
    lamp.light_component.set_editor_property("attenuation_radius", 2000.0)

    for name, (location, rotation) in CAMERAS.items():
        spawn(unreal.CineCameraActor, name, location, rotation)

    unreal.EditorLevelLibrary.save_current_level()
    print("MAKE_SHOTS_LEVEL_OK", LEVEL_PATH)


if __name__ == "__main__":
    main()
