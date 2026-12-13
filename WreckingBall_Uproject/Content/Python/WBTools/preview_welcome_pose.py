"""Toggles a temporary preview of a welcome pose (ANIM) (sub-lot A2): first run spawns TEMP_WelcomePose actors high above the open map
(side and front views) and moves the viewport camera on them; the next run removes them. Never save the map while they exist."""
import unreal

ANIM = "/Game/Art/Character/Soccer/Animation/AS_Welcome_Idea_Loop"  # pose to preview
MESH = "/Game/Art/Character/Soccer/Soccer_Boy_A/SKM_Soccer_Boy_A"
BASE = unreal.Vector(0, 0, 20000)

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
existing = [a for a in actors.get_all_level_actors() if a.get_actor_label().startswith("TEMP_WelcomePose")]
if existing:
    for a in existing:
        actors.destroy_actor(a)
    unreal.log_warning("WBPREVIEW removed {} TEMP actor(s)".format(len(existing)))
else:
    anim = unreal.load_asset(ANIM)
    mesh = unreal.load_asset(MESH)
    # Two copies: yaw 270 as in BP_SoccerPlayer (the camera at +X sees its side), yaw 0 (seen from the front).
    for i, yaw in enumerate((270.0, 0.0)):  # the mesh is the root: its rotation is the actor's
        loc = BASE + unreal.Vector(0, i * 400, 0)
        actor = actors.spawn_actor_from_class(unreal.SkeletalMeshActor, loc, unreal.Rotator(0, 0, yaw))
        actor.set_actor_label("TEMP_WelcomePose_{}".format(i))
        comp = actor.skeletal_mesh_component
        comp.set_skinned_asset_and_update(mesh)
        comp.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
        comp.set_editor_property("animation_data", unreal.SingleAnimationPlayData(anim_to_play=anim, saved_looping=True, saved_playing=False, saved_position=0.0))
        comp.override_animation_data(anim, True, False, 0.0, 1.0)
    floor = actors.spawn_actor_from_class(unreal.StaticMeshActor, BASE + unreal.Vector(0, 200, -1), unreal.Rotator(0, 0, 0))
    floor.set_actor_label("TEMP_WelcomePose_Floor")
    floor.static_mesh_component.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Plane"))
    floor.set_actor_scale3d(unreal.Vector(8, 10, 1))
    # Camera: from +X... looking -X at both (row along Y), a bit above.
    unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(
        BASE + unreal.Vector(650, 200, 180), unreal.Rotator(0, -12, 180))
    unreal.log_warning("WBPREVIEW spawned TEMP actors at {}".format(BASE))
