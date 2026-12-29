# Bodycam movement on QUARK-ENGINE

Port of the Classic camera and movement from asuparabekon/xray-monolith-bodycam.

Included: trailing camera, head roll and shake, footstep camera, sprint sway,
movement inertia with braking steps, weapon lowering, fire impulse, mouse smoothing.
Not included: PiP scopes, arm IK, regrip, Reference mode, NPC rules, movement
physics, Steam Audio, the ImGui window. Scopes stay as QUARK-ENGINE draws them.

Console:

    bodycam_preset 0|1|2                off, balanced, default
    bodycam_camera_decoupling_enable    trailing camera
    bodycam_footstep_camera_enable      head motion on footsteps
    bodycam_movement_inertia_enable     start and stop weight
    bodycam_sprint_transition_enable    sprint sway
    bodycam_vm_lowering_enable          lowered weapon while walking
    bodycam_fire_impulse_enable         weapon kick
    bodycam_mouse_smoothing_enable      mouse smoothing
    bodycam_dump                        lists every setting

Shots go where the weapon points while the bodycam moves the view, whatever
g_firepos and g_aimpos say.
