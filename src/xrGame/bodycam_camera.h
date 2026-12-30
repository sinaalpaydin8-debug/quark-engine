#pragma once
// Classic bodycam for the local actor, ported to QUARK-ENGINE from
// asuparabekon/xray-monolith-bodycam. Camera, movement and arms: no PiP scopes,
// regrip or recoil clips, Reference mode, NPC rules or movement physics.
#include "bodycam_camera_rig.h"
#include "bodycam_simulation.h"
#include "bodycam_mouse_input.h"
#include "bodycam_viewmodel_profile.h"

class CCameraBase;

namespace Bodycam
{
// Arm IK controller for the HUD rig, radians.
struct ArmPose
{
	bool active = false;
	Fvector wrist_rot = { 0.f, 0.f, 0.f };
	Fvector arm_follow_rot = { 0.f, 0.f, 0.f };
	float movement_weight = 0.f;
	float movement_response = kDefaultArmIkMovementResponse;
	float tension = 1.f; // Multiplies the arm spring speeds.
};

// The actor's state for one frame, read once from the engine.
struct ActorFrame
{
	CameraRigInput camera; // Without the movement inertia speed, which CBodycam keeps.
	std::uint32_t move_flags = 0; // ESimMoveFlags
	bool accelerated = false;
	bool weapon_lowered = false;
	bool combat = false;
	bool firearm_equipped = true;
	float weapon_mass = 0.f; // kg; 0 without a weapon.
	float stamina = 1.f; // 0..1
};

// The Classic simulation and camera rig of one actor.
class CBodycam
{
public:
	void Reset(const CCameraBase* camera, float ads_blend);
	// Deltas of the camera's yaw and pitch (CCameraBase angles, radians).
	void AddMouseLookDelta(float yaw_delta, float pitch_delta);
	const CameraComposition& Update(const ActorFrame& frame, CameraRigHost& host);
	const ClassicCameraRig& CameraRig() const { return m_camera_rig; }
	void NotifyShot(float power, bool ads);
	bool GetHudOffset(Fvector& pos, Fvector& rot) const;
	const ArmPose& GetArmPose() const { return m_arm_pose; }
	// Speeds in m/s and the filtered speed over its target, from Movement Inertia.
	void SetMovementSpeed(float filtered_speed, float speed_fraction);

private:
	void ClearViewmodelOutput();

	SimulationState m_state;
	ClassicCameraRig m_camera_rig;
	MouseAimState m_mouse_aim;
	bool m_viewmodel_active = false;
	Fvector m_viewmodel_pos = { 0.f, 0.f, 0.f };
	Fvector m_viewmodel_rot = { 0.f, 0.f, 0.f };
	ArmPose m_arm_pose;
	float m_movement_filtered_speed = 0.f;
	float m_movement_speed_fraction = 0.f;
};

void RegisterConsoleCommands();
} // namespace Bodycam
