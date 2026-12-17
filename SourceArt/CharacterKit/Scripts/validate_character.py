"""Blender 5.3. Check the rig, binding and export collection without saving."""
import json
import math
from pathlib import Path
import bpy


def flat(matrix):
    return [x for row in matrix for x in row]


def signature(rig):
    return {bone.name: [bone.parent.name if bone.parent else 'root',
                        flat(bone.matrix_local), bone.length, bone.use_deform]
            for bone in rig.data.bones}


def validate():
    scene = bpy.context.scene
    if abs(scene.unit_settings.scale_length - .01) > 1e-7:
        raise ValueError("Restore metric unit scale 0.01 (centimetres)")
    name = scene["template"]
    spec = json.loads(Path(__file__).with_name(name + ".json").read_text(encoding="utf-8"))
    rig = scene.objects.get("root")
    if not rig or rig.type != "ARMATURE" or rig.parent:
        raise ValueError("Expected the original unparented root armature")
    if any(abs(x - float(i % 5 == 0)) > 1e-5 for i,x in enumerate(flat(rig.matrix_world))):
        raise ValueError("The root object must keep its identity transform")
    actual = signature(rig)
    if actual.keys() != spec.keys():
        raise ValueError("Changed bones: " + str(actual.keys() ^ spec.keys()))
    for bone, (parent, matrix, length, deform) in actual.items():
        p, rest, size, enabled = spec[bone]
        if (parent != p or deform != enabled or abs(length-size) > .0001 or
                max(abs(a-b) for a,b in zip(matrix, rest)) > .0001):
            raise ValueError("Changed rest bone or parent: " + bone)
    objects = list(bpy.data.collections["EXPORT"].all_objects)
    meshes = [o for o in objects if o.type == 'MESH']
    if not meshes or len(objects) != len(meshes):
        raise ValueError("EXPORT must contain just the meshes to be skinned")
    errors = []
    for obj in meshes:
        mods = [m for m in obj.modifiers if m.type == 'ARMATURE' and m.show_viewport]
        if len(mods) != 1 or mods[0].object != rig or not mods[0].use_vertex_groups:
            errors.append(obj.name + ": use one Armature modifier with root and vertex groups")
        if not obj.visible_get() or obj.hide_render or not obj.data.polygons:
            errors.append(obj.name + ": hidden or empty export object")
        if not obj.data.uv_layers:
            errors.append(obj.name + ": missing UV map")
        groups = {g.index for g in obj.vertex_groups if g.name in actual and actual[g.name][3]}
        bad = 0
        for v in obj.data.vertices:
            total = sum(g.weight for g in v.groups if g.group in groups)
            if not math.isfinite(total) or abs(total-1.0) > .005:
                bad += 1
        if bad:
            errors.append(f"{obj.name}: {bad} vertices with missing or unnormalized bone weights")
    if errors:
        raise ValueError("\n".join(errors))
    print(f"PASS {name}: {len(actual)} bones + root, {len(meshes)} meshes")
    return rig, meshes


if __name__ == "__main__":
    validate()
