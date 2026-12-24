"""Converts the greybox hockey boards of Lv_000_Soccerfield into BP_Destructible_HockeyBoard (devis bandes de hockey, lot HB-3).

Run in the open editor with WB_ContentToolset.RunWBToolsScript. APPLY = False only lists what would change; set it to True to convert.
- Opens the map if it is not the open one (unsaved changes of the open map are discarded: save them before).
- Every SM_Hockeywalls_4m_01 Static Mesh Actor becomes a BP_Destructible_HockeyBoard in the Layout sub-level, folder
  00_Layout/03_Destructible. The greybox pivot is at the end of the 400 cm module (local Y 0..400); the Blueprint origin is at the
  middle of the module, X along it: location = pivot + 200 cm along the greybox Y, yaw = greybox yaw - 90.
- Each SM_HockeyWindow_2m_01 window is matched to the board under it (window centre within the module footprint). The window
  centred near 100 cm from the greybox pivot is Glass A, the one near 300 cm is Glass B; its Z scale becomes GlassAHeight or
  GlassBHeight (0 = no window).
- Stops without changing anything when a window finds no board, two windows share a slot, or a board is rotated or scaled in a way
  the Blueprint cannot reproduce.
- Deletes the greybox actors and saves the persistent level and the Layout sub-level only.
Every line printed starts with WBHB3.
"""

import unreal

APPLY = True

MAP = "/Game/Level/Game/LV_000_Soccerfield/Lv_000_Soccerfield"
LAYOUT_LEVEL = "SubLv_000_Soccerfield_Layout"
FOLDER = "00_Layout/03_Destructible"
BOARD_CLASS = "/Game/Blueprint/Impact/Destructible/BP_Destructible_HockeyBoard"
BOARD_MESH = "SM_Hockeywalls_4m_01"
WINDOW_MESH = "SM_HockeyWindow_2m_01_4BC88AE0"
LABEL = "BP_Destructible_HockeyBoard_%02d"

# Module geometry of the greybox board (relevé du 2026-12-23).
MODULE_LENGTH = 400.0
MODULE_HALF_DEPTH = 60.0  # window centre must lie within this distance of the board axis
HEIGHT_VALUES = (1.0, 1.25, 1.5)


def log(text):
    unreal.log_warning("WBHB3 " + text)


def mesh_name(actor):
    if not isinstance(actor, unreal.StaticMeshActor):
        return None
    mesh = actor.static_mesh_component.static_mesh
    return mesh.get_name() if mesh else None


def nearly(a, b, tol=0.01):
    return abs(a - b) <= tol


def survey(actors):
    boards = sorted([a for a in actors if mesh_name(a) == BOARD_MESH], key=lambda a: a.get_actor_label())
    windows = sorted([a for a in actors if mesh_name(a) == WINDOW_MESH], key=lambda a: a.get_actor_label())
    log("found %d board(s), %d window(s)" % (len(boards), len(windows)))
    errors = []
    plans = {b: {"A": None, "B": None} for b in boards}

    for board in boards:
        rot = board.get_actor_rotation()
        scale = board.get_actor_scale3d()
        if not (nearly(rot.pitch, 0.0) and nearly(rot.roll, 0.0)):
            errors.append("%s is tilted (pitch %.2f roll %.2f)" % (board.get_actor_label(), rot.pitch, rot.roll))
        if not (nearly(scale.x, 1.0) and nearly(scale.y, 1.0) and nearly(scale.z, 1.0)):
            errors.append("%s is scaled %s" % (board.get_actor_label(), scale))

    for window in windows:
        centre, _extent = window.get_actor_bounds(False)
        match = None
        for board in boards:
            local = board.get_actor_transform().inverse_transform_location(centre)
            if 0.0 <= local.y <= MODULE_LENGTH and abs(local.x) <= MODULE_HALF_DEPTH:
                match = (board, local)
                break
        if not match:
            errors.append("window %s finds no board (centre %s)" % (window.get_actor_label(), centre))
            continue
        board, local = match
        slot = "A" if local.y < MODULE_LENGTH * 0.5 else "B"
        if plans[board][slot]:
            errors.append("%s: two windows on slot %s (%s, %s)" % (board.get_actor_label(), slot, plans[board][slot][0].get_actor_label(),
                                                                window.get_actor_label()))
            continue
        scale = window.get_actor_scale3d()
        height = scale.z
        if not any(nearly(height, v) for v in HEIGHT_VALUES):
            errors.append("window %s has an unexpected Z scale %.3f" % (window.get_actor_label(), height))
        if not (nearly(scale.x, 1.0) and nearly(scale.y, 1.0)):
            errors.append("window %s is scaled in X/Y %s" % (window.get_actor_label(), scale))
        base = board.get_actor_transform().inverse_transform_location(window.get_actor_location())
        yaw_delta = (window.get_actor_rotation().yaw - board.get_actor_rotation().yaw) % 180.0
        plans[board][slot] = (window, height, local, base.z, yaw_delta)

    return boards, windows, plans, errors


def target_transform(board):
    transform = board.get_actor_transform()
    location = transform.transform_location(unreal.Vector(0.0, MODULE_LENGTH * 0.5, 0.0))
    rot = board.get_actor_rotation()
    rotation = unreal.Rotator(roll=rot.roll, pitch=rot.pitch, yaw=rot.yaw - 90.0)
    return location, rotation


def main():
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world.get_outermost().get_name() != MAP:
        log("opening %s (unsaved changes of %s discarded)" % (MAP, world.get_outermost().get_name()))
        if not level_sub.load_level(MAP, unreal.LevelEditorUnsavedChangesPolicy.DISCARD):
            log("ERROR cannot open the map")
            return
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()

    board_class = unreal.EditorAssetLibrary.load_blueprint_class(BOARD_CLASS)
    if not board_class:
        log("ERROR %s not found" % BOARD_CLASS)
        return

    boards, windows, plans, errors = survey(actors_sub.get_all_level_actors())
    for index, board in enumerate(boards, 1):
        location, rotation = target_transform(board)
        parts = []
        for slot in ("A", "B"):
            plan = plans[board][slot]
            if plan:
                window, height, local, base_z, yaw_delta = plan
                parts.append("%s=%.2f (%s, along %.1f, off-axis %.1f, base z %.1f, yaw delta %.1f)" % (
                    slot, height, window.get_actor_label(), local.y, local.x, base_z, yaw_delta))
            else:
                parts.append("%s=0" % slot)
        log("%02d %s [%s] -> loc %s yaw %.1f | %s" % (index, board.get_actor_label(), board.get_level().get_outermost().get_name().rsplit("/", 1)[-1],
                                                   location, rotation.yaw, " | ".join(parts)))
    glazed = sum(1 for b in boards if plans[b]["A"] or plans[b]["B"])
    both = sum(1 for b in boards if plans[b]["A"] and plans[b]["B"])
    log("summary: %d boards, %d with windows (%d with two), %d without" % (len(boards), glazed, both, len(boards) - glazed))

    if errors:
        for error in errors:
            log("ERROR " + error)
        log("STOPPED: nothing changed")
        return
    if not APPLY:
        log("PREVIEW only (APPLY = False): nothing changed")
        return

    if not level_sub.set_current_level_by_name(LAYOUT_LEVEL):
        log("ERROR cannot make %s the current level" % LAYOUT_LEVEL)
        return
    # Boards left by an interrupted run (the map had none before the conversion) are removed, so the run starts clean.
    for actor in actors_sub.get_all_level_actors():
        if actor.get_class() == board_class:
            log("removing %s left by an interrupted run" % actor.get_actor_label())
            actors_sub.destroy_actor(actor)

    layout_level = None
    created = []
    old_levels = set()
    for index, board in enumerate(boards, 1):
        location, rotation = target_transform(board)
        new_actor = actors_sub.spawn_actor_from_class(board_class, location, rotation)
        if not new_actor:
            log("ERROR spawn failed for %s; the map is not saved" % board.get_actor_label())
            return
        new_actor.set_actor_label(LABEL % index)
        new_actor.set_folder_path(FOLDER)
        new_actor.set_editor_property("GlassAHeight", plans[board]["A"][1] if plans[board]["A"] else 0.0)
        new_actor.set_editor_property("GlassBHeight", plans[board]["B"][1] if plans[board]["B"] else 0.0)
        layout_level = new_actor.get_level()
        created.append(new_actor)

    if layout_level.get_outermost().get_name().rsplit("/", 1)[-1] != LAYOUT_LEVEL:
        log("ERROR new boards landed in %s; the map is not saved" % layout_level.get_outermost().get_name())
        return

    for actor in boards + windows:
        old_levels.add(actor.get_level().get_outermost())
        actors_sub.destroy_actor(actor)

    for actor in created:
        log("created %s A=%.2f B=%.2f" % (actor.get_actor_label(), actor.get_editor_property("GlassAHeight"),
                                          actor.get_editor_property("GlassBHeight")))
    packages = [layout_level.get_outermost()] + [p for p in old_levels if p != layout_level.get_outermost()]
    saved = unreal.EditorLoadingAndSavingUtils.save_packages(packages, True)
    log("converted %d board(s), deleted %d greybox actor(s), saved %s: %s" % (
        len(created), len(boards) + len(windows), [p.get_name() for p in packages], saved))


main()
log("DONE")
