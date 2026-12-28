"""Build only the Reality gate's single-slot Tripo column material in UE."""
from pathlib import Path
import sys
import unreal as u

# UE runs commandlets by file path without adding their directory to sys.path.
sys.path.insert(0, str(Path(__file__).resolve().parent))
try:
    import GateMaterialCommon as gate
finally:
    sys.path.pop(0)

inputs = {}
for suffix, sampler in (("BaseColor", "COLOR"), ("ORM", "MASKS"), ("Normal", "NORMAL")):
    path = gate.root + "Textures/T_GateDragonColumn_" + suffix
    tex = gate.lib.load_asset(path)
    if not isinstance(tex, u.Texture2D):
        raise RuntimeError(f"Import the column texture before building the material: {path}")
    inputs[suffix] = tex, getattr(u.MaterialSamplerType, "SAMPLERTYPE_" + sampler)

# Resolve all external dependencies before clearing an existing graph.
code = (gate.clip + gate.on_surface("ColumnPos") + gate.shader("GateDragonColumn")
        + gate.shader("GateOptics") + gate.end)
material = gate.begin("M_GateDragonColumn")
material.set_editor_property("FloatPrecisionMode", u.MaterialFloatPrecisionMode.MFPM_FULL)
pins = gate.aperture()
pins["ColumnPos"] = gate.node(u.MaterialExpressionWorldPosition, -1600, -620,
    world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
pins["ColumnN"] = gate.node(u.MaterialExpressionPixelNormalWS, -1600, -410)
uv = gate.node(u.MaterialExpressionTextureCoordinate, -2370, 350, coordinate_index=0)
samples = {}
for i, (suffix, (tex, sampler)) in enumerate(inputs.items()):
    sample = gate.node(u.MaterialExpressionTextureSample, -1930, 90 + i*360,
                       texture=tex, sampler_type=sampler)
    assert gate.graph.connect_material_expressions(uv, "", sample, "UVs")
    samples[suffix] = sample
pins["ColumnColor"] = samples["BaseColor"]
pins["ColumnFinish"] = samples["ORM"]
# UE's default TransformVector is tangent -> world. This retains each mesh's
# tangent handedness when the actor mirrors the pair on the right.
world_normal = gate.node(u.MaterialExpressionTransform, -1390, 800)
assert gate.graph.connect_material_expressions(samples["Normal"], "", world_normal, "")
pins["ColumnDetail"] = world_normal
gate.custom(pins, code, "Dragon column | dawn, portal and engraved bronze")
