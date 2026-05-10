import math

import unreal


ASSET_DIR = "/Game/RGB10A2Test"
MAP_PATH = ASSET_DIR + "/RGB10A2_Test"


def log(message):
    unreal.log("[RGB10A2Test] {0}".format(message))


def ensure_dir(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def delete_asset_if_exists(path):
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("Deleting existing asset {0}".format(path))
        unreal.EditorAssetLibrary.delete_asset(path)


def make_rotator(pitch, yaw, roll=0.0):
    # UE4 Python's positional Rotator constructor is roll, pitch, yaw.
    return unreal.Rotator(roll, pitch, yaw)


def create_emissive_material(name, emissive_color, unlit=True):
    path = ASSET_DIR + "/" + name
    delete_asset_if_exists(path)

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(name, ASSET_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError("Failed to create material {0}".format(path))

    if unlit:
        try:
            material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        except Exception:
            # Some UE4 Python builds expose shading model differently; emissive still works on the default model.
            pass

    color_node = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionConstant3Vector, -320, 0
    )
    color_node.set_editor_property("constant", unreal.LinearColor(
        emissive_color[0], emissive_color[1], emissive_color[2], 1.0
    ))
    unreal.MaterialEditingLibrary.connect_material_property(
        color_node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR
    )
    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    return material


def create_lit_material(name, base_color, roughness=0.75):
    path = ASSET_DIR + "/" + name
    delete_asset_if_exists(path)

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(name, ASSET_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError("Failed to create material {0}".format(path))

    color_node = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionConstant3Vector, -320, -80
    )
    color_node.set_editor_property("constant", unreal.LinearColor(
        base_color[0], base_color[1], base_color[2], 1.0
    ))
    unreal.MaterialEditingLibrary.connect_material_property(
        color_node, "", unreal.MaterialProperty.MP_BASE_COLOR
    )

    roughness_node = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionConstant, -320, 120
    )
    roughness_node.set_editor_property("r", roughness)
    unreal.MaterialEditingLibrary.connect_material_property(
        roughness_node, "", unreal.MaterialProperty.MP_ROUGHNESS
    )

    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    return material


def create_gradient_material():
    name = "M_RGB10A2_SkyGradient"
    path = ASSET_DIR + "/" + name
    delete_asset_if_exists(path)

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(name, ASSET_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError("Failed to create material {0}".format(path))

    try:
        material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        material.set_editor_property("two_sided", True)
    except Exception:
        pass

    dark = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionConstant3Vector, -720, -120
    )
    dark.set_editor_property("constant", unreal.LinearColor(0.120, 0.180, 0.420, 1.0))

    light = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionConstant3Vector, -720, 80
    )
    light.set_editor_property("constant", unreal.LinearColor(1.600, 0.980, 0.760, 1.0))

    texcoord = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionTextureCoordinate, -760, 280
    )

    mask = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionComponentMask, -520, 260
    )
    mask.set_editor_property("r", False)
    mask.set_editor_property("g", True)
    mask.set_editor_property("b", False)
    mask.set_editor_property("a", False)

    lerp = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionLinearInterpolate, -300, 0
    )

    unreal.MaterialEditingLibrary.connect_material_expressions(texcoord, "", mask, "Input")
    unreal.MaterialEditingLibrary.connect_material_expressions(dark, "", lerp, "A")
    unreal.MaterialEditingLibrary.connect_material_expressions(light, "", lerp, "B")
    unreal.MaterialEditingLibrary.connect_material_expressions(mask, "", lerp, "Alpha")
    unreal.MaterialEditingLibrary.connect_material_property(
        lerp, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR
    )

    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    return material


def create_banding_ramp_material():
    name = "M_RGB10A2_BandingRamp"
    path = ASSET_DIR + "/" + name
    delete_asset_if_exists(path)

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(name, ASSET_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError("Failed to create material {0}".format(path))

    try:
        material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        material.set_editor_property("two_sided", True)
    except Exception:
        pass

    dark = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionConstant3Vector, -720, -120
    )
    dark.set_editor_property("constant", unreal.LinearColor(0.020, 0.018, 0.030, 1.0))

    light = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionConstant3Vector, -720, 80
    )
    light.set_editor_property("constant", unreal.LinearColor(0.280, 0.180, 0.320, 1.0))

    texcoord = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionTextureCoordinate, -760, 280
    )

    mask = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionComponentMask, -520, 260
    )
    mask.set_editor_property("r", False)
    mask.set_editor_property("g", True)
    mask.set_editor_property("b", False)
    mask.set_editor_property("a", False)

    lerp = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionLinearInterpolate, -300, 0
    )

    unreal.MaterialEditingLibrary.connect_material_expressions(texcoord, "", mask, "Input")
    unreal.MaterialEditingLibrary.connect_material_expressions(dark, "", lerp, "A")
    unreal.MaterialEditingLibrary.connect_material_expressions(light, "", lerp, "B")
    unreal.MaterialEditingLibrary.connect_material_expressions(mask, "", lerp, "Alpha")
    unreal.MaterialEditingLibrary.connect_material_property(
        lerp, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR
    )

    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    return material


def set_actor_label(actor, label):
    try:
        actor.set_actor_label(label)
    except Exception:
        pass


def set_static_mesh(actor, mesh_path, material):
    mesh = unreal.EditorAssetLibrary.load_asset(mesh_path)
    if not mesh:
        raise RuntimeError("Missing mesh {0}".format(mesh_path))

    comp = actor.static_mesh_component
    comp.set_static_mesh(mesh)
    comp.set_material(0, material)
    return comp


def spawn_static_mesh(label, mesh_path, material, location, rotation, scale):
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.StaticMeshActor, location, rotation)
    set_actor_label(actor, label)
    set_static_mesh(actor, mesh_path, material)
    actor.set_actor_scale3d(scale)
    return actor


def spawn_point_light(label, location, color, intensity, attenuation_radius):
    light = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.PointLight, location, make_rotator(0.0, 0.0))
    set_actor_label(light, label)
    comp = light.get_component_by_class(unreal.PointLightComponent)
    if comp:
        properties = {
            "intensity": intensity,
            "attenuation_radius": attenuation_radius,
            "source_radius": 48.0,
            "soft_source_radius": 96.0,
            "cast_shadows": False,
        }
        for key, value in properties.items():
            try:
                comp.set_editor_property(key, value)
            except Exception as exc:
                log("PointLight property skipped: {0} ({1})".format(key, exc))
        try:
            comp.set_editor_property("light_color", unreal.Color(
                int(max(0.0, min(color[0], 1.0)) * 255.0),
                int(max(0.0, min(color[1], 1.0)) * 255.0),
                int(max(0.0, min(color[2], 1.0)) * 255.0),
                255
            ))
        except Exception as exc:
            log("PointLight color skipped: {0}".format(exc))
    return light


def spawn_sky_light():
    sky_light = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.SkyLight, unreal.Vector(0.0, 0.0, 350.0), make_rotator(0.0, 0.0)
    )
    set_actor_label(sky_light, "RGB10A2_Ambient_SkyLight")
    comp = sky_light.get_component_by_class(unreal.SkyLightComponent)
    if comp:
        properties = {
            "intensity": 0.45,
            "light_color": unreal.Color(185, 205, 255, 255),
        }
        for key, value in properties.items():
            try:
                comp.set_editor_property(key, value)
            except Exception as exc:
                log("SkyLight property skipped: {0} ({1})".format(key, exc))
    return sky_light


def clear_current_level():
    for actor in unreal.EditorLevelLibrary.get_all_level_actors():
        try:
            unreal.EditorLevelLibrary.destroy_actor(actor)
        except Exception as exc:
            log("Actor destroy skipped: {0} ({1})".format(actor.get_name(), exc))


def set_post_process_settings(volume):
    volume.set_editor_property("unbound", True)
    settings = volume.get_editor_property("settings")

    properties = {
        "override_bloom_intensity": True,
        "bloom_intensity": 3.0,
        "override_bloom_threshold": True,
        "bloom_threshold": -1.0,
        # Keep the regular UE4 auto-exposure path, but lock it to a stable EV.
        # AEM_MANUAL makes this test map look much darker than the same material
        # in normal maps, which hides the Bloom/RGB10A2 behavior we want to inspect.
        "override_auto_exposure_method": False,
        "override_auto_exposure_bias": True,
        "auto_exposure_bias": 0.0,
        "override_auto_exposure_min_brightness": True,
        "auto_exposure_min_brightness": 1.0,
        "override_auto_exposure_max_brightness": True,
        "auto_exposure_max_brightness": 1.0,
        "override_motion_blur_amount": True,
        "motion_blur_amount": 0.0,
        "override_vignette_intensity": True,
        "vignette_intensity": 0.0,
    }

    for key, value in properties.items():
        try:
            settings.set_editor_property(key, value)
        except Exception as exc:
            log("PostProcessSettings property skipped: {0} ({1})".format(key, exc))

    volume.set_editor_property("settings", settings)


def look_at_rotation(start, target):
    direction = target - start
    yaw = math.degrees(math.atan2(direction.y, direction.x))
    distance_xy = math.sqrt(direction.x * direction.x + direction.y * direction.y)
    pitch = math.degrees(math.atan2(direction.z, distance_xy))
    return make_rotator(pitch, yaw, 0.0)


def create_level():
    ensure_dir(ASSET_DIR)

    # Do not silently save the currently open map here. If the editor has another
    # dirty level open, save it manually before running this script.

    hot_mat = create_emissive_material("M_RGB10A2_Emissive_32_20_8", (32.0, 20.0, 8.0))
    mid_mat = create_emissive_material("M_RGB10A2_Emissive_16_12_6", (16.0, 12.0, 6.0))
    floor_mat = create_lit_material("M_RGB10A2_NeutralFloor", (0.48, 0.48, 0.48))
    gradient_mat = create_gradient_material()
    banding_mat = create_banding_ramp_material()

    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        log("Loading existing level {0}".format(MAP_PATH))
        if not unreal.EditorLevelLibrary.load_level(MAP_PATH):
            raise RuntimeError("Failed to load level {0}".format(MAP_PATH))
        clear_current_level()
    else:
        log("Creating level {0}".format(MAP_PATH))
        if not unreal.EditorLevelLibrary.new_level(MAP_PATH):
            raise RuntimeError("Failed to create new level {0}".format(MAP_PATH))

    # Camera-friendly background for banding checks.
    spawn_static_mesh(
        "RGB10A2_SmoothGradient_Backdrop",
        "/Engine/BasicShapes/Plane.Plane",
        gradient_mat,
        unreal.Vector(700.0, 0.0, 320.0),
        make_rotator(90.0, 0.0),
        unreal.Vector(16.0, 9.0, 1.0),
    )

    # A deliberately low-luminance ramp. Scale encode with a high HDR range spends
    # very few RGB10A2 codes here, so this panel should reveal the second PPT issue.
    spawn_static_mesh(
        "RGB10A2_Banding_Ramp_Panel",
        "/Engine/BasicShapes/Plane.Plane",
        banding_mat,
        unreal.Vector(520.0, 360.0, 220.0),
        make_rotator(90.0, 0.0),
        unreal.Vector(4.5, 3.0, 1.0),
    )

    # Neutral floor gives the bloom a visible reference.
    spawn_static_mesh(
        "RGB10A2_Neutral_Floor",
        "/Engine/BasicShapes/Plane.Plane",
        floor_mat,
        unreal.Vector(100.0, 0.0, -5.0),
        make_rotator(0.0, 0.0),
        unreal.Vector(16.0, 16.0, 1.0),
    )

    # Two HDR emitters: a large one for bloom shape and a smaller one for color/range comparison.
    spawn_static_mesh(
        "RGB10A2_HDR_Bloom_Sphere_32_20_8",
        "/Engine/BasicShapes/Sphere.Sphere",
        hot_mat,
        unreal.Vector(180.0, -170.0, 115.0),
        make_rotator(0.0, 0.0),
        unreal.Vector(1.65, 1.65, 1.65),
    )

    spawn_point_light(
        "RGB10A2_Warm_PointLight_32_20_8",
        unreal.Vector(180.0, -170.0, 130.0),
        (1.0, 0.78, 0.42),
        8000.0,
        650.0,
    )

    spawn_static_mesh(
        "RGB10A2_HDR_Reference_Sphere_16_12_6",
        "/Engine/BasicShapes/Sphere.Sphere",
        mid_mat,
        unreal.Vector(330.0, 165.0, 105.0),
        make_rotator(0.0, 0.0),
        unreal.Vector(0.85, 0.85, 0.85),
    )

    spawn_point_light(
        "RGB10A2_Soft_PointLight_16_12_6",
        unreal.Vector(330.0, 165.0, 120.0),
        (1.0, 0.70, 0.35),
        2500.0,
        450.0,
    )

    # A blocker silhouette makes bloom edge clipping/clamping easier to see.
    spawn_static_mesh(
        "RGB10A2_Bloom_Edge_Blocker",
        "/Engine/BasicShapes/Cube.Cube",
        floor_mat,
        unreal.Vector(215.0, -100.0, 70.0),
        make_rotator(0.0, 0.0),
        unreal.Vector(0.45, 0.12, 1.4),
    )

    pp = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.PostProcessVolume, unreal.Vector(0.0, 0.0, 100.0), make_rotator(0.0, 0.0)
    )
    set_actor_label(pp, "RGB10A2_PostProcess_FixedExposure_Bloom")
    set_post_process_settings(pp)

    light = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.DirectionalLight, unreal.Vector(-250.0, -250.0, 700.0), make_rotator(-35.0, -35.0)
    )
    set_actor_label(light, "RGB10A2_Soft_DirectionalLight")
    try:
        light.get_component_by_class(unreal.DirectionalLightComponent).set_editor_property("intensity", 1.5)
    except Exception:
        pass

    spawn_sky_light()

    camera_location = unreal.Vector(-620.0, 0.0, 245.0)
    target_location = unreal.Vector(210.0, 0.0, 180.0)
    camera = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.CameraActor, camera_location, look_at_rotation(camera_location, target_location)
    )
    set_actor_label(camera, "RGB10A2_Test_Camera")
    camera.camera_component.set_editor_property("field_of_view", 60.0)
    unreal.EditorLevelLibrary.set_level_viewport_camera_info(
        camera_location, look_at_rotation(camera_location, target_location)
    )

    player_start = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.PlayerStart, unreal.Vector(-550.0, 0.0, 80.0), make_rotator(0.0, 0.0)
    )
    set_actor_label(player_start, "RGB10A2_PlayerStart")

    unreal.EditorLevelLibrary.save_current_level()
    unreal.EditorAssetLibrary.save_directory(ASSET_DIR, only_if_is_dirty=False, recursive=True)
    log("Created RGB10A2 test level: {0}".format(MAP_PATH))
    log("Open it with: OpenLevel {0}".format(MAP_PATH))


create_level()
