"""Background Blender export. Pass the destination FBX after --."""
import sys
from pathlib import Path
import bpy

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from validate_character import validate


def export(path):
    if path.suffix.lower() != '.fbx':
        raise ValueError("Expected an output .fbx path")
    path.parent.mkdir(parents=True, exist_ok=True)
    rig, meshes = validate()
    rig.animation_data_clear()
    rig.data.pose_position = 'REST'
    rig.hide_set(False)
    rig.hide_select = False
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active = rig
    for obj in [rig, *meshes]:
        obj.select_set(True)
        if not obj.select_get():
            raise ValueError("Cannot select " + obj.name)
    bpy.context.view_layer.update()
    result = bpy.ops.export_scene.fbx(
        filepath=str(path), check_existing=False, use_selection=True,
        object_types={'ARMATURE', 'MESH'}, axis_forward='Y', axis_up='Z',
        apply_unit_scale=True, global_scale=1.0, use_mesh_modifiers=True,
        mesh_smooth_type='FACE', use_custom_props=False, add_leaf_bones=False,
        primary_bone_axis='Y', secondary_bone_axis='X', armature_nodetype='ROOT',
        use_armature_deform_only=False, bake_anim=False, path_mode='STRIP')
    if 'FINISHED' not in result:
        raise RuntimeError(str(result))
    print("EXPORTED", path)


if __name__ == "__main__":
    if not bpy.app.background:
        raise RuntimeError("Run in background mode to protect the open scene")
    args = sys.argv[sys.argv.index("--")+1:]
    if len(args) != 1:
        raise ValueError("Pass -- <output.fbx>")
    export(Path(args[0]).resolve())
