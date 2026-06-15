import os

import unreal


PROJECT_DIR = "/Users/serramac/Documents/Unreal Projects/Carnival"
LEVEL_PATHS = [
    "/Game/Carnival",
    "/Game/ThirdPerson/Lvl_ThirdPerson",
]
ROOT_DIR = "/Game/CarnivalGameplay"
BLUEPRINT_DIR = f"{ROOT_DIR}/Blueprints"
MESH_DIR = f"{ROOT_DIR}/Meshes"
TEXTURE_DIR = f"{ROOT_DIR}/Textures"

SOURCE_MESH_PATH = "/Game/MSPresets/MSTextures/MC9400substance/StaticMeshes/SM_pCube1"
TARGET_MESH_PATH = f"{MESH_DIR}/SM_pCube3"
WEAPON_BP_PATH = f"{BLUEPRINT_DIR}/BP_PCube3Weapon"
QR_BP_PATH = f"{BLUEPRINT_DIR}/BP_QRScanTarget"
TEXTURE_FILE = os.path.join(PROJECT_DIR, "Content/CarnivalGameplay/Textures/qr_carnival_weapon.png")


def ensure_directory(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def ensure_mesh_duplicate():
    if unreal.EditorAssetLibrary.does_asset_exist(TARGET_MESH_PATH):
        return

    if not unreal.EditorAssetLibrary.duplicate_asset(SOURCE_MESH_PATH, TARGET_MESH_PATH):
        raise RuntimeError(f"Failed to duplicate {SOURCE_MESH_PATH} to {TARGET_MESH_PATH}")


def import_qr_texture():
    if not os.path.exists(TEXTURE_FILE):
        raise RuntimeError(f"Missing QR texture file: {TEXTURE_FILE}")


def ensure_blueprint(asset_path, parent_class_path):
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        return unreal.EditorAssetLibrary.load_asset(asset_path)

    parent_class = unreal.load_class(None, parent_class_path)
    if not parent_class:
        raise RuntimeError(f"Unable to load class {parent_class_path}")

    factory = unreal.BlueprintFactory()
    factory.set_editor_property("ParentClass", parent_class)

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    package_path, asset_name = asset_path.rsplit("/", 1)
    blueprint = asset_tools.create_asset(asset_name, package_path, unreal.Blueprint, factory)
    if not blueprint:
        raise RuntimeError(f"Failed to create blueprint {asset_path}")
    return blueprint


def get_actor_label(actor):
    try:
        return actor.get_actor_label()
    except Exception:
        return actor.get_name()


def is_static_mesh_actor(actor):
    return actor.get_class().get_name() == "StaticMeshActor"


def find_source_actor(actors):
    for actor in actors:
        if not is_static_mesh_actor(actor):
            continue

        smc = actor.static_mesh_component
        mesh = smc.get_editor_property("static_mesh")
        if not mesh:
            continue

        mesh_path = mesh.get_path_name().split(".", 1)[0]
        if mesh_path == SOURCE_MESH_PATH:
            return actor
    return None


def find_player_start(actors):
    for actor in actors:
        if "PlayerStart" in actor.get_class().get_name():
            return actor
    return None


def destroy_existing_named_actors(actor_subsystem, actors, labels):
    for actor in actors:
        if get_actor_label(actor) in labels:
            actor_subsystem.destroy_actor(actor)


def get_spawn_basis(actors, level_path):
    source_actor = find_source_actor(actors)
    if source_actor:
        return (
            source_actor.get_actor_location(),
            source_actor.get_actor_rotation(),
            source_actor.get_actor_forward_vector(),
            source_actor.get_actor_right_vector(),
            source_actor,
        )

    player_start = find_player_start(actors)
    if player_start:
        forward = player_start.get_actor_forward_vector()
        right = player_start.get_actor_right_vector()
        location = player_start.get_actor_location() + (forward * 300.0) + unreal.Vector(0.0, 120.0, 80.0)
        return location, player_start.get_actor_rotation(), forward, right, None

    unreal.log_warning(f"No source pCube or PlayerStart found in {level_path}; using fallback spawn transform.")
    return (
        unreal.Vector(0.0, 0.0, 120.0),
        unreal.Rotator(0.0, 0.0, 0.0),
        unreal.Vector(1.0, 0.0, 0.0),
        unreal.Vector(0.0, 1.0, 0.0),
        None,
    )


def place_actors_in_level(level_path):
    unreal.EditorLoadingAndSavingUtils.load_map(level_path)

    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actors = list(actor_subsystem.get_all_level_actors())
    source_location, source_rotation, forward, right, source_actor = get_spawn_basis(actors, level_path)

    destroy_existing_named_actors(actor_subsystem, actors, {"BP_PCube3Weapon", "BP_QRScanTarget"})

    if forward.is_nearly_zero():
        forward = unreal.Vector(1.0, 0.0, 0.0)
    if right.is_nearly_zero():
        right = unreal.Vector(0.0, 1.0, 0.0)

    weapon_class = unreal.EditorAssetLibrary.load_blueprint_class(WEAPON_BP_PATH)
    qr_class = unreal.EditorAssetLibrary.load_blueprint_class(QR_BP_PATH)
    if not weapon_class or not qr_class:
        raise RuntimeError("Blueprint classes were not created correctly")

    weapon_actor = actor_subsystem.spawn_actor_from_class(weapon_class, source_location, source_rotation)
    weapon_actor.set_actor_label("BP_PCube3Weapon")

    qr_location = source_location + (forward * 120.0) + (right * 180.0) + unreal.Vector(0.0, 0.0, 50.0)
    qr_rotation = source_rotation
    qr_actor = actor_subsystem.spawn_actor_from_class(qr_class, qr_location, qr_rotation)
    qr_actor.set_actor_label("BP_QRScanTarget")

    if source_actor:
        actor_subsystem.destroy_actor(source_actor)

    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)


def place_actors():
    for level_path in LEVEL_PATHS:
        place_actors_in_level(level_path)


def main():
    ensure_directory(ROOT_DIR)
    ensure_directory(BLUEPRINT_DIR)
    ensure_directory(MESH_DIR)
    ensure_directory(TEXTURE_DIR)

    ensure_mesh_duplicate()
    import_qr_texture()
    ensure_blueprint(WEAPON_BP_PATH, "/Script/Carnival.WeaponCubeActor")
    ensure_blueprint(QR_BP_PATH, "/Script/Carnival.QRScanTargetActor")
    place_actors()

    unreal.log("Weapon and QR setup complete.")


main()
