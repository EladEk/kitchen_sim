"""Run by UnrealEditor-Cmd. Rebuild only the named generated assets."""
from pathlib import Path
import json
import unreal as ue

ROOT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
ART = ROOT / "SourceArt"
FONTS = ROOT / "Content" / "Fonts"
DEST = "/Game/StudioGenerated"
LIB = ue.EditorAssetLibrary
MAT = ue.MaterialEditingLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
MP = ue.MaterialProperty


def import_hebrew_fonts():
    """Import Noto Sans Hebrew faces so the cook emits .ufont payloads for Android."""
    faces = {}
    for stem in ("NotoSansHebrew-Regular", "NotoSansHebrew-Bold"):
        source = FONTS / (stem + ".ttf")
        if not source.is_file():
            raise RuntimeError("Missing " + str(source))
        task = ue.AssetImportTask()
        for key, value in {
            "filename": str(source), "destination_path": DEST, "destination_name": stem,
            "automated": True, "save": True, "replace_existing": True,
            "replace_existing_settings": True,
        }.items():
            task.set_editor_property(key, value)
        TOOLS.import_asset_tasks([task])
        face = LIB.load_asset(DEST + "/" + stem)
        if not isinstance(face, ue.FontFace):
            raise RuntimeError("Expected FontFace for " + stem)
        face.set_editor_property("loading_policy", ue.FontLoadingPolicy.INLINE)
        LIB.save_loaded_asset(face, only_if_is_dirty=False)
        faces[stem] = face
    # Runtime still builds a composite over Roboto; these faces keep the TTF in the cooked pak.
    ue.log("Kitchen Sim Hebrew font faces ready")
    return faces


def textures():
    result = {}
    for source in sorted(ART.iterdir()):
        if source.suffix not in {".png", ".jpg", ".hdr"}:
            continue
        name = source.stem
        task = ue.AssetImportTask()
        for key, value in {
            "filename": str(source), "destination_path": DEST, "destination_name": name,
            "automated": True, "save": True, "replace_existing": True,
            "replace_existing_settings": True,
        }.items():
            task.set_editor_property(key, value)
        TOOLS.import_asset_tasks([task])
        texture = LIB.load_asset(DEST + "/" + name)
        if source.suffix == ".hdr":
            if not isinstance(texture, ue.TextureCube):
                raise RuntimeError("Expected Radiance panorama to import as TextureCube")
        elif not isinstance(texture, ue.Texture2D):
            raise RuntimeError("Missing Texture2D " + name)
        else:
            normal = name.endswith("Normal")
            masks = name.endswith(("Rough", "ORM"))
            fmt = ue.TextureCompressionSettings
            texture.set_editor_property("compression_settings",
                                        fmt.TC_NORMALMAP if normal else fmt.TC_MASKS if masks else fmt.TC_DEFAULT)
            texture.set_editor_property("srgb", not normal and not masks)
            if normal:
                # The project's scanned normal maps use OpenGL green.
                texture.set_editor_property("flip_green_channel", True)
        LIB.save_loaded_asset(texture, only_if_is_dirty=False)
        result[name] = texture
    return result


class Graph:
    def __init__(self, family):
        name = "M_" + family
        path = DEST + "/" + name
        self.m = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(
            name, DEST, ue.Material, ue.MaterialFactoryNew())
        if not isinstance(self.m, ue.Material):
            raise RuntimeError("Cannot create " + path)
        MAT.delete_all_material_expressions(self.m)
        self.m.set_editor_property("two_sided", True)
        self.m.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT if
                                   family == "glass" else ue.BlendMode.BLEND_OPAQUE)
        self.m.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT if
                                   family in ("sky", "glass") else ue.MaterialShadingModel.MSM_DEFAULT_LIT)
        self.rows = {}

    def node(self, kind, col, **props):
        y = self.rows.get(col, 0)
        expr = MAT.create_material_expression(self.m, getattr(ue, "MaterialExpression" + kind),
                                              -260 * col, y)
        self.rows[col] = y + 230
        for key, value in props.items():
            expr.set_editor_property(key, value)
        return expr

    def vector(self, name, rgb):
        return self.node("VectorParameter", 8, parameter_name=name,
                         default_value=ue.LinearColor(*rgb, 1.0))

    def scalar(self, name, value):
        return self.node("ScalarParameter", 7, parameter_name=name, default_value=value)

    def link(self, expr, target, pin):
        source, output = expr if isinstance(expr, tuple) else (expr, "")
        if not MAT.connect_material_expressions(source, output, target, pin):
            raise RuntimeError(f"Cannot connect {output} to {pin} on {target}")

    def op(self, kind, a, b, col):
        expr = self.node(kind, col)
        self.link(a, expr, "A")
        self.link(b, expr, "B")
        return expr

    def output(self, expr, prop):
        source, output = expr if isinstance(expr, tuple) else (expr, "")
        if not MAT.connect_material_property(source, output, prop):
            raise RuntimeError(f"Could not connect {prop}")

    def save(self):
        MAT.recompile_material(self.m)
        if not LIB.save_loaded_asset(self.m, only_if_is_dirty=False):
            raise RuntimeError("Could not save " + self.m.get_name())


def surface(family, maps, scan=None):
    g = Graph(family)
    tint = g.vector("Tint", (0.82, 0.8, 0.74))
    if family == "glass":
        g.output(tint, MP.MP_EMISSIVE_COLOR)
        g.output(g.scalar("Opacity", 0.14), MP.MP_OPACITY)
        g.save()
        return
    base = tint
    rough = g.scalar("Rough", 0.45)
    slots = ue.MaterialSamplerType

    def texture(part, sampler):
        return g.node("TextureSample", 8, texture=maps[family.capitalize() + part],
                      sampler_type=sampler)

    metal = g.scalar("Metal", 0.0)
    if scan:
        def sample(part, sampler):
            return g.node("TextureSample", 8, texture=maps[scan[part]], sampler_type=sampler)
        base = g.op("Multiply", tint, sample("Colour", slots.SAMPLERTYPE_COLOR), 6)
        if "Normal" in scan:
            g.output(sample("Normal", slots.SAMPLERTYPE_NORMAL), MP.MP_NORMAL)
        if "ORM" in scan:
            orm = sample("ORM", slots.SAMPLERTYPE_MASKS)
            rough = g.op("Multiply", rough, (orm, "G"), 5)
            metal = g.op("Multiply", metal, (orm, "B"), 5)
    elif family != "plain":
        if family != "plaster":
            base = g.op("Multiply", tint, texture("Colour", slots.SAMPLERTYPE_COLOR), 6)
        g.output(texture("Normal", slots.SAMPLERTYPE_NORMAL), MP.MP_NORMAL)
        mask = texture("Rough", slots.SAMPLERTYPE_MASKS)
        rough = g.op("Multiply", rough, (mask, "R"), 5)

    vertex = g.node("VertexColor", 8)
    g.output(g.op("Multiply", base, (vertex, "R"), 4), MP.MP_BASE_COLOR)
    g.output(rough, MP.MP_ROUGHNESS)
    g.output(metal, MP.MP_METALLIC)
    window = g.op("Multiply", g.vector("Window", (.5, .55, .6)), (vertex, "G"), 6)
    led = g.op("Multiply", g.vector("LED", (.65, .48, .31)), (vertex, "B"), 6)
    fill = g.op("Multiply", base, g.op("Add", window, led, 5), 4)
    g.output(g.op("Add", fill, g.vector("Glow", (0, 0, 0)), 2), MP.MP_EMISSIVE_COLOR)
    g.save()


def sky():
    g = Graph("sky")
    g.m.set_editor_property("is_sky", True)
    direction = g.node("CameraVectorWS", 8)
    elevation = g.op("DotProduct", direction, g.vector("Up", (0, 0, -1)), 6)
    weight = g.node("Saturate", 5)
    g.link(elevation, weight, "")
    gradient = g.node("LinearInterpolate", 3)
    g.link(g.vector("Horizon", (.88, .85, .78)), gradient, "A")
    g.link(g.vector("Zenith", (.22, .43, .77)), gradient, "B")
    g.link(weight, gradient, "Alpha")
    g.output(gradient, MP.MP_EMISSIVE_COLOR)
    g.save()


LIB.make_directory(DEST)
import_hebrew_fonts()
library = textures()
for key in ("plain", "stone", "wood", "plaster", "floor", "glass"):
    surface(key, library)
for key, scan in json.loads((ART / "scans.json").read_text(encoding="utf-8")).items():
    surface(key, library, scan)
sky()
(ROOT / "Saved" / "StudioMaterials.ready").write_text("5.9\n", encoding="ascii")
ue.log("Kitchen Sim materials ready")
