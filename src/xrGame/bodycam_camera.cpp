#include "stdafx.h"
#include "bodycam_camera.h"
#include "bodycam_settings.h"
#include "../xrEngine/CameraBase.h"
#include <cmath>

namespace Bodycam
{
namespace
{
Fvector ToFvector(const SVec3& value)
{
	Fvector result;
	result.set(value.x, value.y, value.z);
	return result;
}
} // namespace

void CBodycam::ClearViewmodelOutput()
{
	m_viewmodel_active = false;
	m_viewmodel_pos.set(0.f, 0.f, 0.f);
	m_viewmodel_rot.set(0.f, 0.f, 0.f);
}

void CBodycam::SetMovementSpeed(float filtered_speed, float speed_fraction)
{
	m_movement_filtered_speed = filtered_speed;
	m_movement_speed_fraction = speed_fraction;
}

void CBodycam::Reset(const CCameraBase* camera, float ads_blend)
{
	ClearViewmodelOutput();
	m_arm_pose = ArmPose();
	if (!camera)
	{
		m_mouse_aim = MouseAimState();
		m_state = SimulationState();
		m_camera_rig.Reset();
		return;
	}

	float yaw = 0.f;
	float pitch = 0.f;
	camera->vDirection.getHP(yaw, pitch);
	ResetMouseAim(m_mouse_aim, yaw, pitch);
	ResetSimulation(m_state, yaw, pitch, ads_blend);
	m_camera_rig.Reset(yaw, pitch);
}

// The deltas are camera angles; the aim, simulation and rig keep the negated
// heading and pitch of the camera direction.
void CBodycam::AddMouseLookDelta(float yaw_delta, float pitch_delta)
{
	if (!std::isfinite(yaw_delta) || !std::isfinite(pitch_delta))
		return;
	AddMouseAimDelta(m_mouse_aim, -yaw_delta, -pitch_delta);
}

const CameraComposition& CBodycam::Update(const ActorFrame& frame, CameraRigHost& host)
{
	const RuntimeConfig& config = GetConfig();
	const CameraRigSettings camera_settings{ config.camera, config.head, config.footstep, config.sim.sprint.enable };
	CameraRigInput camera = frame.camera;
	camera.inertia_speed = m_movement_filtered_speed;
	const MouseAim mouse_aim = ResolveMouseAim(m_mouse_aim, camera.aim_yaw, camera.aim_pitch);

	SimulationInput input;
	input.dt = camera.dt;
	input.move_flags = frame.move_flags;
	input.ads = camera.ads.active;
	input.ads_blend = camera.ads.blend;
	input.weapon_lowered = frame.weapon_lowered;
	input.combat = frame.combat;
	input.accelerated = frame.accelerated;
	input.firearm_equipped = frame.firearm_equipped;
	input.actor_speed_fraction = m_movement_speed_fraction;
	input.gun_first_follow = camera_settings.FollowLag();
	input.sprint_camera_owned_elsewhere = config.footstep.enable;
	input.mouse_aim_yaw = mouse_aim.yaw;
	input.mouse_aim_pitch = mouse_aim.pitch;
	input.weapon_mass = frame.weapon_mass;
	input.stamina = frame.stamina;

	SimulationOutput sim_output;
	UpdateSimulation(config.sim, m_state, input, sim_output);

	if (sim_output.viewmodel_active)
	{
		m_viewmodel_active = true;
		m_viewmodel_pos = ToFvector(sim_output.viewmodel_pos);
		m_viewmodel_rot = ToFvector(sim_output.viewmodel_rot);
	}
	else
		ClearViewmodelOutput();

	m_arm_pose.active = sim_output.arm_ik_active;
	m_arm_pose.wrist_rot = ToFvector(sim_output.arm_ik_wrist_rot);
	m_arm_pose.arm_follow_rot = ToFvector(sim_output.arm_ik_follow_rot);
	m_arm_pose.movement_weight = sim_output.arm_ik_movement_weight;
	m_arm_pose.movement_response = sim_output.arm_ik_movement_response;
	m_arm_pose.tension = sim_output.arm_ik_tension;

	return m_camera_rig.Compose(camera_settings, camera, m_state.signals, sim_output.sprint_sway, host);
}

void CBodycam::NotifyShot(float power, bool ads)
{
	Bodycam::NotifyShot(GetConfig().sim, m_state, power, ads);
}

bool CBodycam::GetHudOffset(Fvector& pos, Fvector& rot) const
{
	if (!m_viewmodel_active)
		return false;
	pos.set(m_viewmodel_pos);
	rot.set(m_viewmodel_rot);
	return true;
}
} // namespace Bodycam
