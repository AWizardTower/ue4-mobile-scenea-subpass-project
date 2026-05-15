import unreal


ASSET_DIR = "/Game/LuokeEffectValidation"
MAP_PATH = "/Game/RGB10A2Test/RGB10A2_Test"

MATERIAL_NAME = "M_Luoke_Separate_BloomProbe_HardEdge"
ACTOR_LABEL = "Luoke_BloomProbe_Separate_HardEdge"


def log(message):
    unreal.log("[LuokeBloomProbe] {0}".format(message))


def warn(message):
    unreal.log_warning("[LuokeBloomProbe] {0}".format(message))


def ensure_dir(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def set_first_existing_property(obj, names, value):
    for name in names:
        try:
            obj.set_editor_property(name, value)
            log("Set {0}.{1}={2}".format(obj.get_name(), name, value))
            return True
        except Exception:
            pass
    warn("Could not set any of properties {0} on {1}".format(names, obj.get_name()))
    return False


def create_or_load_material():
    path = ASSET_DIR + "/" + MATERIAL_NAME
    material = None
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = unreal.EditorAssetLibrary.load_asset(path)
        log("Reusing {0}".format(path))
    else:
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        material = tools.create_asset(MATERIAL_NAME, ASSET_DIR, unreal.Material, unreal.MaterialFactoryNew())
        if not material:
            raise RuntimeError("Failed to create {0}".format(path))

        emissive = unreal.MaterialEditingLibrary.create_material_expression(
            material, unreal.MaterialExpressionConstant3Vector, -360, -120
        )
        emissive.set_editor_property("constant", unreal.LinearColor(40.0, 20.0, 4.0, 1.0))
        unreal.MaterialEditingLibrary.connect_material_property(
            emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR
        )

        opacity = unreal.MaterialEditingLibrary.create_material_expression(
            material, unreal.MaterialExpressionConstant, -360, 80
        )
        opacity.set_editor_property("r", 1.0)
        unreal.MaterialEditingLibrary.connect_material_property(
            opacity, "", unreal.MaterialProperty.MP_OPACITY
        )

    set_first_existing_property(material, ["blend_mode"], unreal.BlendMode.BLEND_TRANSLUCENT)
    set_first_existing_property(material, ["shading_model"], unreal.MaterialShadingModel.MSM_UNLIT)
    set_first_existing_property(material, ["two_sided"], True)
    set_first_existing_property(material, ["bEnableSeparateTranslucency", "enable_separate_translucency"], True)
    set_first_existing_property(material, ["bEnableMobileSeparateTranslucency", "enable_mobile_separate_translucency"], True)

    unreal.MaterialEditingLibrary.recompile_material(material)
    try:
        material.post_edit_change()
    except Exception:
        pass
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    return material


def set_actor_label(actor, label):
    try:
        actor.set_actor_label(label, mark_dirty=True)
    except TypeError:
        actor.set_actor_label(label)


def find_actor_by_label(label):
    for actor in unreal.EditorLevelLibrary.get_all_level_actors():
        try:
            if actor.get_actor_label() == label:
                return actor
        except Exception:
            pass
    return None


def tag_as_effect(actor):
    tags = list(actor.get_editor_property("tags"))
    effect_tag = unreal.Name("Effect")
    if effect_tag not in tags:
        tags.append(effect_tag)
        actor.set_editor_property("tags", tags)


def find_reference_location():
    preferred_labels = [
        "Luoke_Separate_TestSphere",
        "Luoke_Clean_CPU_Particle_Separate",
        "RGB10A2_HDR_Reference_Sphere_16_12_6",
        "RGB10A2_HDR_Bloom_Sphere_32_20_8",
    ]

    for label in preferred_labels:
        actor = find_actor_by_label(label)
        if actor:
            location = actor.get_actor_location()
            log("Using {0} as placement reference.".format(label))
            return unreal.Vector(location.x, location.y, location.z)

    warn("No reference actor found; using fallback placement.")
    return unreal.Vector(0.0, -260.0, 240.0)


def create_or_update_probe_actor(material):
    existing = find_actor_by_label(ACTOR_LABEL)
    if existing:
        actor = existing
        log("Updating existing actor {0}; position is preserved.".format(ACTOR_LABEL))
    else:
        reference = find_reference_location()
        location = unreal.Vector(reference.x, reference.y - 220.0, reference.z + 120.0)
        actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
            unreal.StaticMeshActor,
            location,
            unreal.Rotator(0.0, 0.0, 0.0),
        )
        set_actor_label(actor, ACTOR_LABEL)
        log("Spawned {0} at {1}".format(ACTOR_LABEL, location))

    tag_as_effect(actor)

    mesh = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube")
    component = actor.get_component_by_class(unreal.StaticMeshComponent)
    component.set_static_mesh(mesh)
    component.set_material(0, material)
    component.set_world_scale3d(unreal.Vector(0.55, 0.05, 0.55))
    component.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    return actor


def main():
    ensure_dir(ASSET_DIR)

    world = unreal.EditorLevelLibrary.get_editor_world()
    if not world or world.get_name() != "RGB10A2_Test":
        log("Loading target map {0}".format(MAP_PATH))
        if not unreal.EditorLevelLibrary.load_level(MAP_PATH):
            raise RuntimeError("Failed to load level {0}".format(MAP_PATH))

    material = create_or_load_material()
    actor = create_or_update_probe_actor(material)

    unreal.EditorLevelLibrary.save_current_level()
    log("Done. Actor={0}, Material={1}. Use luoke_effects_scenea and toggle showflag.Bloom to verify whether this protected separate translucent probe enters Bloom.".format(
        actor.get_actor_label(),
        material.get_path_name()))


main()
