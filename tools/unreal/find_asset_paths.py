import unreal


names = ["SM_pCube3", "SM_pCube2", "SM_pCube1", "SM_pCube4"]
registry = unreal.AssetRegistryHelpers.get_asset_registry()
root = unreal.Name("/Game")
assets = registry.get_assets_by_path(root, recursive=True)

for name in names:
    unreal.log(f"=== {name} ===")
    matched = [a for a in assets if a.asset_name == name]
    if not matched:
        unreal.log("NOT_FOUND")
        continue
    for asset in matched:
        unreal.log(asset.package_name)
