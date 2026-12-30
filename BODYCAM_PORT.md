# Bodycam movement and arms on QUARK-ENGINE

Port of the Classic camera, movement and arm handling from asuparabekon/xray-monolith-bodycam.

Included: trailing camera, head roll and shake, footstep camera, sprint sway,
movement inertia with braking steps, weapon lowering, fire impulse, mouse smoothing,
arm IK, shoulders that follow the view, elbows that settle after a turn, and a weapon
that moves with steps, starts and stops.
Not included: PiP scopes, regrip and recoil clips (they need recorded asset packets),
Reference mode, NPC rules, movement physics, Steam Audio, the ImGui window.
Scopes stay as QUARK-ENGINE draws them.

Branches: `main` has the arms; `bodycam-v1` is the first version, camera and movement only.

Defaults are tuned for motion comfort: no head roll or shake, light footsteps, no
sprint lunge, and one camera follow speed for slow and fast turns.

Console:

    bodycam_preset 0|1|2                        off, balanced, default (resets every bodycam setting)
    bodycam_arm_ik_enable                       wrists and arms bend with the mouse and the walk
    bodycam_arm_ik_chain_enable                 shoulders follow the displayed view
    bodycam_directional_weapon_inertia_enable   elbows settle after a turn
    bodycam_movement_linked_handling_enable     weapon moves with steps, starts and stops
    bodycam_arm_ik_strength 0..4                how far the arms bend
    bodycam_zoom_sensitivity 0..1               share of the scope's mouse slowdown given back
    bodycam_unarmed_camera_lag 0..1             share of the look lag kept without a gun in the hands
    bodycam_footstep_camera_sprint 0..1         share of the head motion kept while sprinting
    bodycam_camera_decoupling_enable            trailing camera
    bodycam_footstep_camera_enable              head motion on footsteps
    bodycam_movement_inertia_enable             start and stop weight
    bodycam_sprint_transition_enable            sprint sway
    bodycam_vm_lowering_enable                  lowered weapon while walking
    bodycam_fire_impulse_enable                 weapon kick
    bodycam_mouse_smoothing_enable              mouse smoothing
    bodycam_dump                                lists every setting

The arms run in `player_hud::update`, after the hand models are animated and before the
weapon is attached to them. They stay out of the way of script animations, reloads and
scripted hand IK.

Shots go where the weapon points while the bodycam moves the view, whatever
g_firepos and g_aimpos say.
