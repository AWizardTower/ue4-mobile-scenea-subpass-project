import unreal


ASSET_DIR = "/Game/LuokeEffectValidation"
MAP_PATH = "/Game/RGB10A2Test/RGB10A2_Test"

SOURCE_SPARKS = "/Game/StarterContent/Particles/P_Sparks"
SOURCE_CLEAN_CPU_PARTICLE = "/Game/StarterContent/Particles/P_Smoke"
SOURCE_MATERIALS = {
    "/Game/StarterContent/Particles/Materials/M_Spark": "M_Spark_LuokeSeparate",
    "/Game/StarterContent/Particles/Materials/M_Radial_Gradient": "M_Radial_Gradient_LuokeSeparate",
    "/Game/StarterContent/Particles/Materials/M_smoke_subUV": "M_smoke_subUV_LuokeSeparate",
}

TEST_MATERIAL_NAME = "M_Luoke_Separate_TestSphere"
SPARKS_COPY_NAME = "P_Sparks_LuokeSeparate"
CLEAN_CPU_PARTICLE_NAME = "P_Luoke_CleanCPUSeparate"
TEST_SPHERE_LABEL = "Luoke_Separate_TestSphere"
SPARKS_COPY_LABEL = "Luoke_P_Sparks_Separate_Copy"
CLEAN_CPU_PARTICLE_LABEL = "Luoke_Clean_CPU_Particle_Separate"


def log(message):
    unreal.log("[LuokeEffectValidation] {0}".format(message))


def warn(message):
    unreal.log_warning("[LuokeEffectValidation] {0}".format(message))


def ensure_dir(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def delete_asset_if_exists(path):
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("Deleting existing validation asset {0}".format(path))
        unreal.EditorAssetLibrary.delete_asset(path)


def load_asset_if_exists(path):
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        asset = unreal.EditorAssetLibrary.load_asset(path)
        if asset:
            log("Reusing existing validation asset {0}".format(path))
            return asset
    return None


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


def enable_mobile_separate_translucency(material):
    set_first_existing_property(material, ["bEnableSeparateTranslucency", "enable_separate_translucency"], True)
    set_first_existing_property(material, ["bEnableMobileSeparateTranslucency", "enable_mobile_separate_translucency"], True)
    set_first_existing_property(material, ["bUsedWithParticleSprites", "used_with_particle_sprites"], True)
    try:
        unreal.MaterialEditingLibrary.recompile_material(material)
    except Exception as exc:
        warn("Material recompile failed for {0}: {1}".format(material.get_name(), exc))
    try:
        material.post_edit_change()
    except Exception:
        pass
    unreal.EditorAssetLibrary.save_loaded_asset(material)


def create_simple_separate_material():
    path = ASSET_DIR + "/" + TEST_MATERIAL_NAME
    material = load_asset_if_exists(path)
    if material:
        set_first_existing_property(material, ["blend_mode"], unreal.BlendMode.BLEND_TRANSLUCENT)
        set_first_existing_property(material, ["shading_model"], unreal.MaterialShadingModel.MSM_UNLIT)
        set_first_existing_property(material, ["two_sided"], True)
        enable_mobile_separate_translucency(material)
        return material

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(TEST_MATERIAL_NAME, ASSET_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError("Failed to create {0}".format(path))

    set_first_existing_property(material, ["blend_mode"], unreal.BlendMode.BLEND_TRANSLUCENT)
    set_first_existing_property(material, ["shading_model"], unreal.MaterialShadingModel.MSM_UNLIT)
    set_first_existing_property(material, ["two_sided"], True)
    enable_mobile_separate_translucency(material)

    color = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionConstant3Vector, -360, -80
    )
    color.set_editor_property("constant", unreal.LinearColor(1.0, 0.72, 0.08, 1.0))

    opacity = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionConstant, -360, 100
    )
    opacity.set_editor_property("r", 0.82)

    unreal.MaterialEditingLibrary.connect_material_property(
        color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR
    )
    unreal.MaterialEditingLibrary.connect_material_property(
        opacity, "", unreal.MaterialProperty.MP_OPACITY
    )

    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    log("Created simple mobile-separate translucent material {0}".format(path))
    return material


def duplicate_materials_for_sparks():
    mapping = {}
    for source_path, target_name in SOURCE_MATERIALS.items():
        source = unreal.EditorAssetLibrary.load_asset(source_path)
        if not source:
            warn("Missing source material {0}".format(source_path))
            continue

        target_path = ASSET_DIR + "/" + target_name
        duplicated = load_asset_if_exists(target_path)
        if not duplicated:
            duplicated = unreal.EditorAssetLibrary.duplicate_asset(source_path, target_path)
        if not duplicated:
            warn("Failed to duplicate {0} -> {1}".format(source_path, target_path))
            continue

        enable_mobile_separate_translucency(duplicated)
        mapping[source_path] = duplicated
        log("Duplicated and marked mobile separate material {0}".format(target_path))
    return mapping


def asset_path_without_object_name(asset):
    if not asset:
        return ""
    return asset.get_path_name().split(".")[0]


def duplicate_sparks_system(material_mapping):
    target_path = ASSET_DIR + "/" + SPARKS_COPY_NAME
    copied_system = load_asset_if_exists(target_path)
    if not copied_system:
        copied_system = unreal.EditorAssetLibrary.duplicate_asset(SOURCE_SPARKS, target_path)
    if not copied_system:
        raise RuntimeError("Failed to duplicate {0} -> {1}".format(SOURCE_SPARKS, target_path))

    changed_slots = 0
    try:
        emitters = copied_system.get_editor_property("emitters")
    except Exception:
        emitters = []
        warn("Could not read emitters from copied particle system.")

    for emitter in emitters:
        try:
            lod_levels = emitter.get_editor_property("lod_levels")
        except Exception:
            lod_levels = []

        for lod in lod_levels:
            try:
                required_module = lod.get_editor_property("required_module")
                current_material = required_module.get_editor_property("material")
            except Exception:
                continue

            source_key = asset_path_without_object_name(current_material)
            if source_key in material_mapping:
                required_module.set_editor_property("material", material_mapping[source_key])
                changed_slots += 1

    try:
        copied_system.post_edit_change()
    except Exception:
        pass
    unreal.EditorAssetLibrary.save_loaded_asset(copied_system)
    log("Copied P_Sparks and replaced {0} required-module material slot(s).".format(changed_slots))
    return copied_system


def duplicate_clean_cpu_particle_system():
    target_path = ASSET_DIR + "/" + CLEAN_CPU_PARTICLE_NAME
    copied_system = load_asset_if_exists(target_path)
    if not copied_system:
        copied_system = unreal.EditorAssetLibrary.duplicate_asset(SOURCE_CLEAN_CPU_PARTICLE, target_path)
    if not copied_system:
        raise RuntimeError("Failed to duplicate {0} -> {1}".format(SOURCE_CLEAN_CPU_PARTICLE, target_path))

    unreal.EditorAssetLibrary.save_loaded_asset(copied_system)
    log("Prepared clean CPU particle system copy {0}".format(target_path))
    return copied_system


def set_actor_label(actor, label):
    try:
        actor.set_actor_label(label)
    except Exception:
        actor.set_editor_property("actor_label", label)


def tag_as_effect(actor):
    try:
        actor.set_editor_property("tags", [unreal.Name("Effect")])
    except Exception as exc:
        warn("Failed to tag {0} as Effect: {1}".format(actor.get_name(), exc))


def remove_existing_validation_actors():
    for actor in unreal.EditorLevelLibrary.get_all_level_actors():
        try:
            label = actor.get_actor_label()
        except Exception:
            label = actor.get_name()
        if label in (TEST_SPHERE_LABEL, SPARKS_COPY_LABEL, CLEAN_CPU_PARTICLE_LABEL):
            log("Removing existing validation actor {0}".format(label))
            unreal.EditorLevelLibrary.destroy_actor(actor)


def find_reference_location():
    for actor in unreal.EditorLevelLibrary.get_all_level_actors():
        try:
            label = actor.get_actor_label()
        except Exception:
            label = actor.get_name()
        if label == "P_Sparks":
            location = actor.get_actor_location()
            log("Using existing P_Sparks actor as placement reference: {0}".format(location))
            return location

    warn("Could not find actor label P_Sparks; using fallback validation placement.")
    return unreal.Vector(0.0, 0.0, 220.0)


def spawn_test_sphere(material, location):
    mesh = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Sphere")
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.StaticMeshActor,
        unreal.Vector(location.x, location.y - 180.0, location.z + 80.0),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    set_actor_label(actor, TEST_SPHERE_LABEL)
    tag_as_effect(actor)

    component = actor.get_component_by_class(unreal.StaticMeshComponent)
    component.set_static_mesh(mesh)
    component.set_material(0, material)
    component.set_world_scale3d(unreal.Vector(0.45, 0.45, 0.45))
    log("Spawned {0}".format(TEST_SPHERE_LABEL))
    return actor


def spawn_sparks_copy(particle_system, location):
    spawn_location = unreal.Vector(location.x, location.y + 180.0, location.z)
    rotation = unreal.Rotator(0.0, 0.0, 0.0)
    actor = None

    try:
        actor = unreal.EditorLevelLibrary.spawn_actor_from_object(particle_system, spawn_location, rotation)
    except Exception as exc:
        warn("spawn_actor_from_object failed: {0}".format(exc))

    if not actor:
        try:
            actor = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.Emitter, spawn_location, rotation)
            component = actor.get_component_by_class(unreal.ParticleSystemComponent)
            if component:
                component.set_editor_property("template", particle_system)
                try:
                    component.activate_system(True)
                except Exception:
                    pass
        except Exception as exc:
            warn("Emitter spawn fallback failed: {0}".format(exc))

    if not actor:
        raise RuntimeError("Failed to spawn copied P_Sparks validation actor.")

    set_actor_label(actor, SPARKS_COPY_LABEL)
    tag_as_effect(actor)
    log("Spawned {0}".format(SPARKS_COPY_LABEL))
    return actor


def spawn_particle_copy(particle_system, label, location, y_offset):
    spawn_location = unreal.Vector(location.x, location.y + y_offset, location.z)
    rotation = unreal.Rotator(0.0, 0.0, 0.0)
    actor = None

    try:
        actor = unreal.EditorLevelLibrary.spawn_actor_from_object(particle_system, spawn_location, rotation)
    except Exception as exc:
        warn("spawn_actor_from_object failed for {0}: {1}".format(label, exc))

    if not actor:
        try:
            actor = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.Emitter, spawn_location, rotation)
            component = actor.get_component_by_class(unreal.ParticleSystemComponent)
            if component:
                component.set_editor_property("template", particle_system)
                try:
                    component.activate_system(True)
                except Exception:
                    pass
        except Exception as exc:
            warn("Emitter spawn fallback failed for {0}: {1}".format(label, exc))

    if not actor:
        raise RuntimeError("Failed to spawn validation particle actor {0}.".format(label))

    set_actor_label(actor, label)
    tag_as_effect(actor)
    log("Spawned {0}".format(label))
    return actor


def apply_sparks_component_material_overrides(actor, material_mapping):
    component = actor.get_component_by_class(unreal.ParticleSystemComponent)
    if not component:
        warn("Could not find ParticleSystemComponent on {0}; material overrides skipped.".format(actor.get_name()))
        return 0

    override_order = [
        "/Game/StarterContent/Particles/Materials/M_Radial_Gradient",
        "/Game/StarterContent/Particles/Materials/M_smoke_subUV",
        "/Game/StarterContent/Particles/Materials/M_Spark",
    ]

    override_count = 0
    for slot_index, source_path in enumerate(override_order):
        material = material_mapping.get(source_path)
        if material:
            component.set_material(slot_index, material)
            override_count += 1
            log("Set {0} ParticleSystemComponent material slot {1} to {2}".format(
                SPARKS_COPY_LABEL,
                slot_index,
                material.get_path_name()))

    return override_count


def apply_component_material_to_first_slots(actor, material, slot_count):
    component = actor.get_component_by_class(unreal.ParticleSystemComponent)
    if not component:
        warn("Could not find ParticleSystemComponent on {0}; material overrides skipped.".format(actor.get_name()))
        return 0

    override_count = 0
    for slot_index in range(slot_count):
        component.set_material(slot_index, material)
        override_count += 1
        log("Set {0} ParticleSystemComponent material slot {1} to {2}".format(
            CLEAN_CPU_PARTICLE_LABEL,
            slot_index,
            material.get_path_name()))
    return override_count


def main():
    ensure_dir(ASSET_DIR)

    # Work in the target map but do not rebuild or clear it.
    world = unreal.EditorLevelLibrary.get_editor_world()
    if not world or world.get_name() != "RGB10A2_Test":
        log("Loading target map {0}".format(MAP_PATH))
        if not unreal.EditorLevelLibrary.load_level(MAP_PATH):
            raise RuntimeError("Failed to load level {0}".format(MAP_PATH))

    simple_material = create_simple_separate_material()
    copied_materials = duplicate_materials_for_sparks()
    copied_sparks = duplicate_sparks_system(copied_materials)
    clean_cpu_particle = duplicate_clean_cpu_particle_system()

    remove_existing_validation_actors()
    reference_location = find_reference_location()
    spawn_test_sphere(simple_material, reference_location)
    sparks_actor = spawn_sparks_copy(copied_sparks, reference_location)
    override_count = apply_sparks_component_material_overrides(sparks_actor, copied_materials)
    log("Applied {0} scene-instance material override(s) to {1}.".format(override_count, SPARKS_COPY_LABEL))
    clean_cpu_actor = spawn_particle_copy(clean_cpu_particle, CLEAN_CPU_PARTICLE_LABEL, reference_location, 360.0)
    clean_override_count = apply_component_material_to_first_slots(clean_cpu_actor, simple_material, 4)
    log("Applied {0} simple material override(s) to {1}.".format(clean_override_count, CLEAN_CPU_PARTICLE_LABEL))

    unreal.EditorLevelLibrary.save_current_level()
    log("Done. Run luoke_effects_scenea: scene should be black, Character actors visible, {0} should be visible if mobile separate translucency is active; {1} tests the copied P_Sparks path; {2} tests a CPU-only particle path.".format(TEST_SPHERE_LABEL, SPARKS_COPY_LABEL, CLEAN_CPU_PARTICLE_LABEL))


main()
