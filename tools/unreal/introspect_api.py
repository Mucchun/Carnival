import unreal


def dump(name, obj):
    unreal.log(f"=== {name} ===")
    for attr in sorted(dir(obj)):
        if attr.startswith("_"):
            continue
        unreal.log(attr)


dump("EditorAssetLibrary", unreal.EditorAssetLibrary)
dump("EditorLevelLibrary", unreal.EditorLevelLibrary)
if hasattr(unreal, "SubobjectDataSubsystem"):
    dump("SubobjectDataSubsystem", unreal.SubobjectDataSubsystem)
if hasattr(unreal, "SubobjectDataBlueprintFunctionLibrary"):
    dump(
        "SubobjectDataBlueprintFunctionLibrary",
        unreal.SubobjectDataBlueprintFunctionLibrary,
    )
if hasattr(unreal, "BlueprintEditorLibrary"):
    dump("BlueprintEditorLibrary", unreal.BlueprintEditorLibrary)
if hasattr(unreal, "BlueprintFactory"):
    dump("BlueprintFactory", unreal.BlueprintFactory)
if hasattr(unreal, "AssetToolsHelpers"):
    dump("AssetToolsHelpers", unreal.AssetToolsHelpers)
