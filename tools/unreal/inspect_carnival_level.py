import unreal


LEVEL_PATH = "/Game/Carnival"


def actor_label(actor):
    try:
        return actor.get_actor_label()
    except Exception:
        return actor.get_name()


unreal.EditorLoadingAndSavingUtils.load_map(LEVEL_PATH)
actors = unreal.EditorLevelLibrary.get_all_level_actors()

for actor in actors:
    if not isinstance(actor, unreal.StaticMeshActor):
        continue

    smc = actor.static_mesh_component
    mesh = smc.get_editor_property("static_mesh")
    if not mesh:
        continue

    mesh_name = mesh.get_name()
    if "pCube" not in mesh_name and "SM_pCube" not in mesh_name:
        continue

    unreal.log(f"ACTOR={actor_label(actor)}")
    unreal.log(f"ACTOR_NAME={actor.get_name()}")
    unreal.log(f"MESH_NAME={mesh_name}")
    unreal.log(f"MESH_PATH={mesh.get_path_name()}")
    unreal.log(f"LOCATION={actor.get_actor_location()}")
    unreal.log("---")
