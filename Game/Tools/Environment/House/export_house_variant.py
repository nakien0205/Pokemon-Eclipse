"""Export one accepted House Blender source to its matching FBX without saving it."""

from pathlib import Path

import bpy


SOURCE_PATH = Path(bpy.data.filepath)
EXPORT_NAMES = {
    "House_Proportional.blend": "House_Proportional.fbx",
    "House_Compact.blend": "House_Compact.fbx",
}


def is_preview_object(obj: bpy.types.Object) -> bool:
    return any("preview" in collection.name.lower() for collection in obj.users_collection)


def main() -> None:
    try:
        export_name = EXPORT_NAMES[SOURCE_PATH.name]
    except KeyError as error:
        raise RuntimeError(f"Unsupported House source: {SOURCE_PATH}") from error

    mesh_objects = [
        obj
        for obj in bpy.context.scene.objects
        if obj.type == "MESH" and obj.visible_get() and not is_preview_object(obj)
    ]
    if not mesh_objects:
        raise RuntimeError(f"No House mesh objects selected in {SOURCE_PATH}")

    bpy.ops.object.select_all(action="DESELECT")
    for obj in mesh_objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = mesh_objects[0]

    export_path = SOURCE_PATH.parent / export_name
    bpy.ops.export_scene.fbx(
        filepath=str(export_path),
        use_selection=True,
        object_types={"MESH"},
        apply_unit_scale=True,
        use_mesh_modifiers=True,
        path_mode="COPY",
        embed_textures=True,
        add_leaf_bones=False,
    )
    print(f"EXPORTED_HOUSE_FBX={export_path}")
    print(f"EXPORTED_HOUSE_MESH_COUNT={len(mesh_objects)}")


if __name__ == "__main__":
    main()
