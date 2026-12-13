"""Authors the welcome poses of the soccer character (devis main-menu-hub, sub-lot A2), placeholder animations built from the reference
pose of SKM_Soccer_Boy_A in component space (forward +Y, up +Z): rigid rotations of bone subtrees, then the local transforms are keyed
on every frame (static loops).
- AS_Welcome_Prone_Loop: lying on the belly, propped on the elbows, knees bent with the feet up (held during the welcome screen).
- AS_Welcome_Idea_Loop: kneeling upright, right arm raised, looking up at the welcome camera, "I've got an idea!" (after Start).
Run again to rebuild the assets after changing the pose values below (WB Tools script, editor open)."""
import math
import unreal

MESH = "/Game/Art/Character/Soccer/Soccer_Boy_A/SKM_Soccer_Boy_A"
FOLDER = "/Game/Art/Character/Soccer/Animation"
FPS = 30
FRAMES = 30  # 1 s, static pose

# ---- Prone pose values (degrees, cm) ----
HIPS_HEIGHT = 20.0
HIPS_FORWARD = -35.0
SPINE_LIFT = (8.0, 10.0, 12.0)  # Spine, Spine1, Spine2: chest raised
NECK_LIFT = 30.0
HEAD_LIFT = 30.0
UPPER_ARM_DIR = (0.3, 0.15, -1.0)   # left side (x mirrored on the right): down to the floor, a bit forward and out
FOREARM_DIR = (-0.35, 0.94, 0.0)     # left side: forward on the floor, toward the middle
THIGH_DIR = (0.15, -1.0, -0.05)      # left side: back along the floor, a bit apart
SHIN_DIR_LEFT = (0.0, -0.25, 1.0)    # feet up
SHIN_DIR_RIGHT = (0.0, -0.75, 0.65)

# ---- Idea pose values (degrees, cm; directions in component space, left side unless named) ----
IDEA_KNEE_HEIGHT = 7.0                 # knees on the floor
IDEA_THIGH_DIR = (0.12, 0.08, -1.0)    # thighs down, a bit apart and forward
IDEA_SHIN_DIR = (0.0, -1.0, -0.04)     # shins flat on the floor, backward
IDEA_FOOT_DIR = (0.0, -1.0, -0.15)     # top of the feet on the floor, toes back
IDEA_TOE_DIR = (0.0, -1.0, 0.0)        # toes flat, backward
IDEA_SPINE_BACK = (2.0, 3.0, 4.0)      # Spine, Spine1, Spine2: chest proud, slight lean back
IDEA_HIPS_ROLL = 6.0                   # pelvis tilt about +Y: hips pushed toward the raised (left) side
IDEA_SPINE_SIDE = (-4.0, -5.0, -5.0)   # Spine, Spine1, Spine2: torso leans right, left side stretched, left shoulder up
IDEA_NECK_UP = 10.0                    # looking up at the camera
IDEA_HEAD_UP = 14.0
IDEA_HEAD_TILT = 12.0                  # head tilted toward the raised (left) arm
IDEA_RAISED_UPPER_ARM = (0.45, -0.3, 1.0)   # left arm: up, out to the side and back (not in front of the face)
IDEA_RAISED_FOREARM = (0.2, -0.25, 1.0)     # left forearm: up, a bit back
IDEA_RAISED_HAND = (0.1, -0.15, 1.0)        # left hand: fingers up
IDEA_LOW_UPPER_ARM = (0.4, 0.15, -0.9)      # right arm (mirrored): relaxed down, a bit out
IDEA_LOW_FOREARM = (0.15, 0.5, -0.85)       # right forearm (mirrored): slightly bent forward
# ---- Vector / quaternion math (Hamilton, same as FQuat) ----
def v_add(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def v_sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def v_dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def v_cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def v_norm(a):
    l = math.sqrt(v_dot(a, a))
    return (a[0] / l, a[1] / l, a[2] / l)


def q_axis_angle(axis, deg):
    axis = v_norm(axis)
    h = math.radians(deg) * 0.5
    s = math.sin(h)
    return (axis[0] * s, axis[1] * s, axis[2] * s, math.cos(h))


def q_mul(a, b):  # a * b: b first, then a
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by,
            aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw,
            aw * bw - ax * bx - ay * by - az * bz)


def q_rot(q, v):
    p = q_mul(q_mul(q, (v[0], v[1], v[2], 0.0)), (-q[0], -q[1], -q[2], q[3]))
    return (p[0], p[1], p[2])


def q_from_to(a, b):
    a, b = v_norm(a), v_norm(b)
    c = v_cross(a, b)
    d = v_dot(a, b)
    if d < -0.9999:
        return q_axis_angle((1, 0, 0) if abs(a[0]) < 0.9 else (0, 1, 0), 180.0)
    q = (c[0], c[1], c[2], 1.0 + d)
    l = math.sqrt(sum(x * x for x in q))
    return tuple(x / l for x in q)


# ---- Skeleton ----
mesh = unreal.load_asset(MESH)
skeleton = mesh.skeleton
ref = unreal.AnimPoseExtensions.get_reference_pose(skeleton)
bones = [str(b) for b in unreal.AnimPoseExtensions.get_bone_names(ref)]


def owner(name):
    """Bone whose rigid subtree contains name (fingers and end bones follow their hand, head or foot)."""
    for side in ("Left", "Right"):
        if (name.startswith(side + "Hand") and name != side + "Hand") or (name.startswith("Ctrl_") and name.endswith(side)):
            return side + "Hand"
        if name.startswith(side + "Toe") and name != side + "ToeBase":
            return side + "ToeBase"
    if name.startswith("HeadTop"):
        return "Head"
    return None


PARENT = {"Spine": "Hips", "Spine1": "Spine", "Spine2": "Spine1", "Neck": "Spine2", "Head": "Neck",
          "LeftShoulder": "Spine2", "LeftArm": "LeftShoulder", "LeftForeArm": "LeftArm", "LeftHand": "LeftForeArm",
          "RightShoulder": "Spine2", "RightArm": "RightShoulder", "RightForeArm": "RightArm", "RightHand": "RightForeArm",
          "LeftUpLeg": "Hips", "LeftLeg": "LeftUpLeg", "LeftFoot": "LeftLeg", "LeftToeBase": "LeftFoot",
          "RightUpLeg": "Hips", "RightLeg": "RightUpLeg", "RightFoot": "RightLeg", "RightToeBase": "RightFoot"}


def ancestors(name):
    out = set()
    cur = owner(name) or PARENT.get(name)
    while cur:
        out.add(cur)
        cur = PARENT.get(cur)
    return out


SUBTREE = {b: [c for c in bones if c == b or b in ancestors(c)] for b in bones}

REF_POS, REF_ROT = {}, {}
for b in bones:
    t = unreal.AnimPoseExtensions.get_bone_pose(ref, b, unreal.AnimPoseSpaces.WORLD)
    REF_POS[b] = (t.translation.x, t.translation.y, t.translation.z)
    r = t.rotation
    REF_ROT[b] = (r.x, r.y, r.z, r.w)
pos, rot = {}, {}


def reset_pose():
    pos.clear()
    rot.clear()
    pos.update(REF_POS)
    rot.update(REF_ROT)


def rotate_subtree(bone, q, pivot=None):
    pivot = pivot if pivot else pos[bone]
    for c in SUBTREE[bone]:
        pos[c] = v_add(pivot, q_rot(q, v_sub(pos[c], pivot)))
        rot[c] = q_mul(q, rot[c])


def aim(bone, child, direction):
    cur = v_sub(pos[child], pos[bone])
    rotate_subtree(bone, q_from_to(cur, direction))


def mirror(d):
    return (-d[0], d[1], d[2])


def translate_all(offset):
    for b in bones:
        pos[b] = v_add(pos[b], offset)


def pose_prone():
    # 1. Lie on the belly: up (+Z) becomes forward (+Y), the front faces the floor.
    rotate_subtree("Hips", q_axis_angle((1, 0, 0), -90.0))
    # 2. Chest and head raised (positive angle about +X lifts +Y toward +Z).
    for bone, angle in zip(("Spine", "Spine1", "Spine2"), SPINE_LIFT):
        rotate_subtree(bone, q_axis_angle((1, 0, 0), angle))
    rotate_subtree("Neck", q_axis_angle((1, 0, 0), NECK_LIFT))
    rotate_subtree("Head", q_axis_angle((1, 0, 0), HEAD_LIFT))
    # 3. Elbows on the floor, forearms forward.
    aim("LeftArm", "LeftForeArm", UPPER_ARM_DIR)
    aim("RightArm", "RightForeArm", mirror(UPPER_ARM_DIR))
    aim("LeftForeArm", "LeftHand", FOREARM_DIR)
    aim("RightForeArm", "RightHand", mirror(FOREARM_DIR))
    # 4. Legs back along the floor, knees bent, feet up.
    aim("LeftUpLeg", "LeftLeg", THIGH_DIR)
    aim("RightUpLeg", "RightLeg", mirror(THIGH_DIR))
    aim("LeftLeg", "LeftFoot", SHIN_DIR_LEFT)
    aim("RightLeg", "RightFoot", mirror(SHIN_DIR_RIGHT))
    # 5. Place the hips.
    translate_all(v_sub((pos["Hips"][0], HIPS_FORWARD, HIPS_HEIGHT), pos["Hips"]))


def pose_idea():
    # 1. Pelvis tilted (contrapposto), then legs: tall kneel, thighs down, shins and feet flat on the floor behind.
    rotate_subtree("Hips", q_axis_angle((0, 1, 0), IDEA_HIPS_ROLL))  # positive about +Y tilts the top toward +X (left side)
    for side, mir in (("Left", lambda d: d), ("Right", mirror)):
        aim(side + "UpLeg", side + "Leg", mir(IDEA_THIGH_DIR))
        aim(side + "Leg", side + "Foot", mir(IDEA_SHIN_DIR))
        aim(side + "Foot", side + "ToeBase", mir(IDEA_FOOT_DIR))
        aim(side + "ToeBase", side + "Toe_End", mir(IDEA_TOE_DIR))
    # 2. Chest proud and leaning right (left side stretched), head up toward the camera and tilted toward the raised arm.
    for bone, back, side in zip(("Spine", "Spine1", "Spine2"), IDEA_SPINE_BACK, IDEA_SPINE_SIDE):
        rotate_subtree(bone, q_axis_angle((1, 0, 0), back))
        rotate_subtree(bone, q_axis_angle((0, 1, 0), side))
    rotate_subtree("Neck", q_axis_angle((1, 0, 0), IDEA_NECK_UP))
    rotate_subtree("Head", q_axis_angle((1, 0, 0), IDEA_HEAD_UP))
    rotate_subtree("Head", q_axis_angle((0, 1, 0), IDEA_HEAD_TILT))
    # 3. Left arm raised to the side and back, fingers up; right arm relaxed.
    aim("LeftArm", "LeftForeArm", IDEA_RAISED_UPPER_ARM)
    aim("LeftForeArm", "LeftHand", IDEA_RAISED_FOREARM)
    aim("LeftHand", "LeftHandIndex1", IDEA_RAISED_HAND)
    aim("RightArm", "RightForeArm", mirror(IDEA_LOW_UPPER_ARM))
    aim("RightForeArm", "RightHand", mirror(IDEA_LOW_FOREARM))
    # 4. Knees on the floor.
    knee = min(pos["LeftLeg"][2], pos["RightLeg"][2])
    translate_all((0.0, 0.0, IDEA_KNEE_HEIGHT - knee))


def write_anim(name):
    # Component pose -> local transforms (parents first).
    pose = unreal.AnimPoseExtensions.get_reference_pose(skeleton)
    for b in bones:
        t = unreal.AnimPoseExtensions.get_bone_pose(pose, b, unreal.AnimPoseSpaces.WORLD)
        t.translation = unreal.Vector(*pos[b])
        t.rotation = unreal.Quat(*rot[b])
        result = unreal.AnimPoseExtensions.set_bone_pose(pose, t, b, unreal.AnimPoseSpaces.WORLD)
        if isinstance(result, unreal.AnimPose):  # Python returns the modified struct (ref parameter)
            pose = result
    path = FOLDER + "/" + name
    anim = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if not anim:
        factory = unreal.AnimSequenceFactory()
        factory.set_editor_property("target_skeleton", skeleton)
        anim = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.AnimSequence, factory)
    controller = anim.controller
    controller.open_bracket("Author welcome pose")
    try:
        controller.set_frame_rate(unreal.FrameRate(FPS, 1))
        controller.set_number_of_frames(unreal.FrameNumber(FRAMES))
        controller.remove_all_bone_tracks()
        keys = FRAMES + 1
        for b in bones:
            local = unreal.AnimPoseExtensions.get_bone_pose(pose, b, unreal.AnimPoseSpaces.LOCAL)
            controller.add_bone_track(b)
            controller.set_bone_track_keys(b, [local.translation] * keys, [local.rotation] * keys, [local.scale3d] * keys)
    finally:
        controller.close_bracket()
    anim.set_editor_property("enable_root_motion", False)
    unreal.EditorAssetLibrary.save_loaded_asset(anim, False)
    check = unreal.AnimPoseExtensions.get_anim_pose_at_time(anim, 0.5, unreal.AnimPoseEvaluationOptions())
    hips = unreal.AnimPoseExtensions.get_bone_pose(check, "Hips", unreal.AnimPoseSpaces.WORLD).translation
    lowest = min(bones, key=lambda b: pos[b][2])
    unreal.log_warning("WBPOSE saved {}: hips evaluated ({:.1f},{:.1f},{:.1f}) expected ({:.1f},{:.1f},{:.1f}); lowest {} z={:.1f}; head z={:.1f}; hands z={:.1f}/{:.1f}".format(
        path, hips.x, hips.y, hips.z, *pos["Hips"], lowest, pos[lowest][2], pos["Head"][2], pos["LeftHand"][2], pos["RightHand"][2]))


for anim_name, build in (("AS_Welcome_Prone_Loop", pose_prone), ("AS_Welcome_Idea_Loop", pose_idea)):
    reset_pose()
    build()
    write_anim(anim_name)
