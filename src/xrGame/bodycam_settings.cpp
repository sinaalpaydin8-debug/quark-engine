#include "stdafx.h"
#include "bodycam_settings.h"
#include <algorithm>
#include <cmath>

namespace Bodycam
{
namespace
{
const RuntimeConfig kDefaults;
RuntimeConfig g_config = kDefaults;
} // namespace

RuntimeConfig& GetConfig()
{
	return g_config;
}

float ZoomViewShare(float fov_share)
{
	return std::clamp(fov_share / kPlainAimFov, 0.01f, 1.f);
}

float ZoomMouseScale(float fov_share)
{
	const float zoom = ZoomViewShare(fov_share);
	return zoom < 1.f ? kPlainAimFov * std::pow(zoom, 1.f - g_config.zoom_sensitivity) : fov_share;
}

#define BODYCAM_FLOAT(name, member, minimum, maximum) { #name, "bodycam_" #name, &g_config.member, kDefaults.member, minimum, maximum }
#define BODYCAM_BOOL(name, member) { #name, "bodycam_" #name, &g_config.member, kDefaults.member, kDefaults.member }

namespace
{
// The one definition of every setting: Lua name, console name, storage,
// default and range. The UI scripts refer to settings by name only.
const FloatBinding g_float_bindings[] = {
	BODYCAM_FLOAT(mouse_smoothing_time_ms, mouse_smoothing.time_ms, 0.f, 60.f),
	BODYCAM_FLOAT(zoom_sensitivity, zoom_sensitivity, 0.f, 1.f),
	// Footstep camera.
	BODYCAM_FLOAT(footstep_camera_bob, footstep.bob, 0.f, 2.f),
	BODYCAM_FLOAT(footstep_camera_posture, footstep.posture, 0.f, 2.f),
	BODYCAM_FLOAT(footstep_camera_sprint_lunge, footstep.sprint_lunge, 0.f, 2.f),
	BODYCAM_FLOAT(footstep_camera_ads, footstep.ads, 0.f, 1.f),
	BODYCAM_FLOAT(footstep_camera_sprint, footstep.sprint, 0.f, 1.f),

	// Camera decoupling: head roll and shake, hip and ADS response, the follow lag.
	BODYCAM_FLOAT(camera_reference_roll, head.roll, 0.f, 2.f),
	BODYCAM_FLOAT(camera_reference_shake, head.shake, 0.f, 2.f),
	BODYCAM_FLOAT(unarmed_camera_lag, camera.unarmed_lag, 0.f, 1.f),
	BODYCAM_FLOAT(hip_camera_inner_zone_response, camera.hip.inner_gain, 0.f, 1.f),
	BODYCAM_FLOAT(hip_camera_follow_speed, camera.hip.follow_speed, 0.1f, 30.f),
	BODYCAM_FLOAT(hip_camera_follow_damping, camera.hip.follow_damping, 0.f, 3.f),
	BODYCAM_FLOAT(hip_camera_deadzone_yaw, camera.hip.deadzone_yaw, 0.f, 30.f),
	BODYCAM_FLOAT(hip_camera_deadzone_pitch, camera.hip.deadzone_pitch, 0.f, 30.f),
	BODYCAM_FLOAT(hip_camera_soft_follow_yaw, camera.hip.softzone_yaw, 0.f, 45.f),
	BODYCAM_FLOAT(hip_camera_soft_follow_pitch, camera.hip.softzone_pitch, 0.f, 45.f),
	BODYCAM_FLOAT(hip_camera_max_yaw_offset, camera.hip.max_yaw, 0.f, 90.f),
	BODYCAM_FLOAT(hip_camera_max_pitch_offset, camera.hip.max_pitch, 0.f, 90.f),
	BODYCAM_FLOAT(hip_camera_position_scale, camera.hip.pos, 0.f, 0.25f),
	BODYCAM_FLOAT(ads_camera_inner_zone_response, camera.ads.inner_gain, 0.f, 1.f),
	BODYCAM_FLOAT(ads_camera_follow_speed, camera.ads.follow_speed, 0.1f, 30.f),
	BODYCAM_FLOAT(ads_camera_follow_damping, camera.ads.follow_damping, 0.f, 3.f),
	BODYCAM_FLOAT(ads_camera_deadzone_yaw, camera.ads.deadzone_yaw, 0.f, 30.f),
	BODYCAM_FLOAT(ads_camera_deadzone_pitch, camera.ads.deadzone_pitch, 0.f, 30.f),
	BODYCAM_FLOAT(ads_camera_soft_follow_yaw, camera.ads.softzone_yaw, 0.f, 45.f),
	BODYCAM_FLOAT(ads_camera_soft_follow_pitch, camera.ads.softzone_pitch, 0.f, 45.f),
	BODYCAM_FLOAT(ads_camera_max_yaw_offset, camera.ads.max_yaw, 0.f, 90.f),
	BODYCAM_FLOAT(ads_camera_max_pitch_offset, camera.ads.max_pitch, 0.f, 90.f),
	BODYCAM_FLOAT(ads_camera_position_scale, camera.ads.pos, 0.f, 0.25f),
	BODYCAM_FLOAT(movement_camera_position_scale, camera.move_pos, 0.f, 0.25f),
	BODYCAM_FLOAT(camera_follow_lag_speed_min, camera.follow.lag_speed_min, 0.1f, 30.f),
	BODYCAM_FLOAT(camera_follow_lag_speed_max, camera.follow.lag_speed_max, 0.1f, 60.f),
	BODYCAM_FLOAT(camera_follow_lag_response, camera.follow.lag_response, 0.1f, 30.f),
	BODYCAM_FLOAT(camera_follow_aim_smoothing, camera.follow.control_smoothing, 1.f, 60.f),

	// Shared input smoothing: mouse speed and movement intent.
	BODYCAM_FLOAT(movement_smoothing_speed, sim.input.move_filter, 0.1f, 60.f),

	// Movement inertia. Speed mods own the target speed; bodycam owns time-to-target.
	BODYCAM_FLOAT(movement_acceleration_time, movement_inertia.accel_time, 0.f, 2.f),
	BODYCAM_FLOAT(movement_deceleration_time, movement_inertia.decel_time, 0.f, 2.f),
	BODYCAM_FLOAT(movement_turn_response, movement_inertia.turn_response, 0.f, 1.f),
	BODYCAM_FLOAT(movement_stop_response, movement_inertia.stop_response, 0.f, 2.f),
	BODYCAM_FLOAT(movement_sprint_speed_scale, movement_inertia.sprint_speed_scale, 0.1f, 3.f),

	// Sprint transition camera sway.
	BODYCAM_FLOAT(sprint_camera_sway_strength, sim.sprint.strength, 0.f, 2.f),
	BODYCAM_FLOAT(sprint_camera_sway_smoothing, sim.sprint.smoothness, 0.f, 1.f),

	// Fire impulse.
	BODYCAM_FLOAT(hip_fire_weapon_impulse, sim.fire.hip, 0.f, 5.f),
	BODYCAM_FLOAT(ads_fire_weapon_impulse, sim.fire.ads, 0.f, 5.f),
	BODYCAM_FLOAT(fire_impulse_ads_scale, sim.fire.ads_scale, 0.f, 1.f),
	BODYCAM_FLOAT(fire_impulse_follow_speed, sim.fire.follow_speed, 0.1f, 30.f),
	BODYCAM_FLOAT(fire_impulse_damping, sim.fire.damping, 0.f, 3.f),
	BODYCAM_FLOAT(fire_impulse_decay_speed, sim.fire.decay, 0.1f, 60.f),
	BODYCAM_FLOAT(fire_impulse_max_position_offset, sim.fire.pos_cap, 0.f, 0.5f),
	BODYCAM_FLOAT(fire_impulse_max_rotation_offset, sim.fire.rot_cap, 0.f, 45.f),
	BODYCAM_FLOAT(fire_impulse_kick_drop, sim.fire.kick_drop, 0.f, 0.01f),
	BODYCAM_FLOAT(fire_impulse_kick_back, sim.fire.kick_back, 0.f, 0.02f),
	BODYCAM_FLOAT(fire_impulse_kick_pitch, sim.fire.kick_pitch, 0.f, 2.f),
	BODYCAM_FLOAT(fire_impulse_kick_roll, sim.fire.kick_roll, 0.f, 1.f),

	// Viewmodel lowering.
	BODYCAM_FLOAT(vm_lowering_pitch, sim.lowering.pitch, -45.f, 45.f),
	BODYCAM_FLOAT(vm_lowering_yaw, sim.lowering.yaw, -45.f, 45.f),
	BODYCAM_FLOAT(vm_lowering_roll, sim.lowering.roll, -45.f, 45.f),
	BODYCAM_FLOAT(vm_lowering_x, sim.lowering.x, -1.f, 1.f),
	BODYCAM_FLOAT(vm_lowering_y, sim.lowering.y, -1.f, 1.f),
	BODYCAM_FLOAT(vm_lowering_z, sim.lowering.z, -1.f, 1.f),
	BODYCAM_FLOAT(vm_safemode_lowering_y_offset, sim.lowering.holster_offset, 0.f, 0.2f),
	BODYCAM_FLOAT(vm_lowering_slow_walk_influence, sim.lowering.slow_walk, 0.f, 1.f),
	BODYCAM_FLOAT(vm_lowering_walk_influence, sim.lowering.walk, 0.f, 1.f),
	BODYCAM_FLOAT(vm_lowering_movement_influence, sim.lowering.move, 0.f, 1.f),
	BODYCAM_FLOAT(vm_lowering_enter_speed, sim.lowering.speed, 0.f, 1.f),
	BODYCAM_FLOAT(vm_lowering_return_speed, sim.lowering.return_speed, 0.f, 1.f),
	BODYCAM_FLOAT(vm_lowering_fire_suppression_time, sim.lowering.fire_timeout, 0.f, 2.f),
	BODYCAM_FLOAT(vm_lowering_ads_release_time, sim.lowering.aim_timeout, 0.f, 2.f),
	BODYCAM_FLOAT(vm_lowering_combat_suppression_time, sim.lowering.combat_timeout, 0.f, 30.f),
	BODYCAM_FLOAT(vm_lowering_layer_weight, sim.lowering.weight, 0.f, 1.f),

	// Arm Inverse Kinematics.
	BODYCAM_FLOAT(arm_ik_strength, sim.arm_ik.strength, 0.f, 4.f),
	BODYCAM_FLOAT(arm_ik_wrist_settle_time, sim.arm_ik.wrist_settle_time, 0.16f, 3.f),
	BODYCAM_FLOAT(arm_ik_follow_settle_time, sim.arm_ik.follow_settle_time, 0.16f, 3.f),
	BODYCAM_FLOAT(arm_ik_follow_scale, sim.arm_ik.arm_follow_scale, 0.f, 1.f),
	BODYCAM_FLOAT(arm_ik_ads_scale, sim.arm_ik.ads_scale, 0.f, 1.f),
	BODYCAM_FLOAT(arm_ik_mouse_strength, sim.arm_ik.mouse_strength, 0.f, 4.f),
	BODYCAM_FLOAT(arm_ik_mouse_sensitivity, sim.arm_ik.mouse_sensitivity, 0.1f, 4.f),
	BODYCAM_FLOAT(arm_ik_mouse_max_yaw, sim.arm_ik.mouse_max_yaw, 0.f, 30.f),
	BODYCAM_FLOAT(arm_ik_mouse_max_pitch, sim.arm_ik.mouse_max_pitch, 0.f, 30.f),
	BODYCAM_FLOAT(arm_ik_mouse_max_roll, sim.arm_ik.mouse_max_roll, 0.f, 45.f),
	BODYCAM_FLOAT(arm_ik_movement_strength, sim.arm_ik.movement_strength, 0.f, 4.f),
	BODYCAM_FLOAT(arm_ik_movement_response, sim.arm_ik.movement_response, 0.1f, 40.f),
	BODYCAM_FLOAT(arm_ik_slow_walk_scale, sim.arm_ik.slow_walk_scale, 0.f, 1.f),
	BODYCAM_FLOAT(arm_ik_mouse_pitch, sim.arm_ik.mouse_pitch, -20.f, 20.f),
	BODYCAM_FLOAT(arm_ik_mouse_yaw, sim.arm_ik.mouse_yaw, -20.f, 20.f),
	BODYCAM_FLOAT(arm_ik_mouse_roll, sim.arm_ik.mouse_roll, -30.f, 30.f),
	BODYCAM_FLOAT(arm_ik_wrist_scale, sim.arm_ik.wrist_scale, 0.f, 1.f),
	BODYCAM_FLOAT(arm_ik_layer_weight, sim.arm_ik.weight, 0.f, 1.f),
	BODYCAM_FLOAT(arm_ik_body_follow, sim.arm_ik.body_follow, 0.f, 1.f),
	BODYCAM_FLOAT(arm_ik_shoulder_settle_time, sim.arm_ik.shoulder_settle_time, 0.03f, 1.f),
	BODYCAM_FLOAT(arm_ik_shoulder_bounce, sim.arm_ik.shoulder_bounce, 0.f, 100.f),
	BODYCAM_FLOAT(arm_ik_shrug_max, sim.arm_ik.shrug_max, 0.f, 30.f),
	BODYCAM_FLOAT(arm_ik_reach_softness, sim.arm_ik.reach_softness, 0.f, 15.f),
	BODYCAM_FLOAT(arm_ik_ads_tension, sim.arm_ik.ads_tension, 0.25f, 3.f),
	BODYCAM_FLOAT(arm_ik_sprint_tension, sim.arm_ik.sprint_tension, 0.25f, 3.f),
	BODYCAM_FLOAT(arm_ik_weight_influence, sim.arm_ik.weight_influence, 0.f, 1.f),
	BODYCAM_FLOAT(arm_ik_fatigue_tension, sim.arm_ik.fatigue_tension, 0.25f, 1.f),
};

BoolBinding g_bool_bindings[] = {
	// Classic features: one enable flag each.
	BODYCAM_BOOL(mouse_smoothing_enable, mouse_smoothing.enable),
	BODYCAM_BOOL(camera_decoupling_enable, camera.enable),
	BODYCAM_BOOL(camera_continuous_follow_enable, camera.follow_lag),
	BODYCAM_BOOL(footstep_camera_enable, footstep.enable),
	BODYCAM_BOOL(vm_lowering_enable, sim.lowering.enable),
	BODYCAM_BOOL(vm_lowering_disable_in_combat, sim.lowering.disable_in_combat),
	BODYCAM_BOOL(arm_ik_enable, sim.arm_ik.enable),
	BODYCAM_BOOL(arm_ik_chain_enable, sim.arm_ik.chain),
	BODYCAM_BOOL(arm_ik_fatigue_enable, sim.arm_ik.fatigue),
	BODYCAM_BOOL(directional_weapon_inertia_enable, handling.directional_weapon_inertia),
	BODYCAM_BOOL(movement_linked_handling_enable, handling.movement_linked_handling),
	BODYCAM_BOOL(fire_impulse_enable, sim.fire.enable),
	BODYCAM_BOOL(sprint_transition_enable, sim.sprint.enable),
	BODYCAM_BOOL(movement_inertia_enable, movement_inertia.enable),
	BODYCAM_BOOL(movement_inertia_disable_ads, movement_inertia.disable_ads),
};

#undef BODYCAM_BOOL
#undef BODYCAM_FLOAT

constexpr int kPresetOff = 0;

// Every feature a preset switches: off in the off preset, on in the others.
bool* const g_preset_features[] = {
	&g_config.camera.enable,
	&g_config.sim.lowering.enable,
	&g_config.sim.fire.enable,
	&g_config.sim.arm_ik.enable,
	&g_config.handling.directional_weapon_inertia,
	&g_config.handling.movement_linked_handling,
	&g_config.sim.sprint.enable,
	&g_config.movement_inertia.enable,
	&g_config.footstep.enable,
	&g_config.mouse_smoothing.enable,
};

struct PresetFloat
{
	float* value;
	float off, balanced;
};

const PresetFloat g_preset_floats[] = {
	{ &g_config.zoom_sensitivity, 0.f, 0.5f },
	{ &g_config.camera.hip.inner_gain, 0.f, 0.04f },
	{ &g_config.camera.hip.follow_speed, 12.f, 7.f },
	{ &g_config.camera.hip.deadzone_yaw, 1.f, 1.5f },
	{ &g_config.camera.hip.deadzone_pitch, 0.75f, 1.f },
	{ &g_config.camera.hip.softzone_yaw, 2.f, 4.f },
	{ &g_config.camera.hip.softzone_pitch, 1.5f, 3.f },
	{ &g_config.camera.hip.max_yaw, 4.f, 9.f },
	{ &g_config.camera.hip.max_pitch, 3.f, 6.f },
	{ &g_config.camera.hip.pos, 0.f, 0.025f },
	{ &g_config.camera.move_pos, 0.f, 0.012f },
	{ &g_config.sim.fire.follow_speed, 9.f, 6.f },
	{ &g_config.sim.fire.ads_scale, 0.f, 0.3f },
	{ &g_config.sim.fire.hip, 0.f, 5.0f },
	{ &g_config.sim.fire.ads, 0.f, 1.0f },
	{ &g_config.movement_inertia.accel_time, 0.10f, 0.30f },
	{ &g_config.movement_inertia.decel_time, 0.10f, 0.40f },
	{ &g_config.movement_inertia.turn_response, 0.f, 0.45f },
	{ &g_config.movement_inertia.stop_response, 0.10f, 0.50f },
	{ &g_config.movement_inertia.sprint_speed_scale, 1.f, 1.f },
	{ &g_config.sim.sprint.strength, 0.f, 0.85f },
	{ &g_config.sim.sprint.smoothness, 0.45f, 0.45f },
	// Both presets share these values.
	{ &g_config.camera.hip.follow_damping, 1.f, 1.f },
	{ &g_config.sim.fire.damping, 1.f, 1.f },
	{ &g_config.sim.arm_ik.follow_settle_time, .6444f, .6444f }, // 1.44 Hz
	{ &g_config.sim.arm_ik.ads_scale, 0.55f, 0.55f },
	{ &g_config.sim.arm_ik.mouse_sensitivity, 2.f, 2.f },
	{ &g_config.sim.arm_ik.mouse_max_yaw, 5.25f, 5.25f },
	{ &g_config.sim.arm_ik.mouse_max_pitch, 13.5f, 13.5f },
	{ &g_config.sim.arm_ik.mouse_max_roll, 18.3f, 18.3f },
	{ &g_config.sim.arm_ik.mouse_yaw, 20.f, 20.f },
};

void SyncConsoleMirrors()
{
	for (BoolBinding& binding : g_bool_bindings)
		binding.console_value = *binding.value;
}

const FloatBinding* FindFloat(LPCSTR name)
{
	if (name)
		for (const FloatBinding& binding : g_float_bindings)
			if (xr_strcmp(binding.name, name) == 0)
				return &binding;
	return nullptr;
}

BoolBinding* FindBool(LPCSTR name)
{
	if (name)
		for (BoolBinding& binding : g_bool_bindings)
			if (xr_strcmp(binding.name, name) == 0)
				return &binding;
	return nullptr;
}
} // namespace

const FloatBinding* GetFloatBindings(u32& count)
{
	count = _countof(g_float_bindings);
	return g_float_bindings;
}

BoolBinding* GetBoolBindings(u32& count)
{
	count = _countof(g_bool_bindings);
	return g_bool_bindings;
}

void DumpConfigBindings()
{
	Msg("* bodycam config floats=%u bools=%u", static_cast<u32>(_countof(g_float_bindings)), static_cast<u32>(_countof(g_bool_bindings)));
	for (const FloatBinding& binding : g_float_bindings)
		Msg("* bodycam config %s (%s)=%0.4f default=%0.4f range[%0.4f %0.4f]", binding.name, binding.console_name, *binding.value,
			binding.default_value, binding.min_value, binding.max_value);
	for (const BoolBinding& binding : g_bool_bindings)
		Msg("* bodycam config %s (%s)=%d default=%d", binding.name, binding.console_name, *binding.value ? 1 : 0,
			binding.default_value ? 1 : 0);
}

bool FootstepCameraEnabled()
{
	return g_config.footstep.enable;
}

bool SprintTransitionEnabled()
{
	return g_config.sim.sprint.enable;
}

bool AnyEffectEnabled()
{
	const RuntimeConfig& config = g_config;
	return config.camera.enable || config.sim.sprint.enable || config.sim.lowering.enable || config.sim.fire.enable ||
		config.footstep.enable || config.sim.arm_ik.enable || config.handling.directional_weapon_inertia ||
		config.handling.movement_linked_handling;
}

bool GetFloat(LPCSTR name, float& value)
{
	const FloatBinding* binding = FindFloat(name);
	if (binding)
		value = *binding->value;
	return !!binding;
}

bool SetFloat(LPCSTR name, float value)
{
	if (!std::isfinite(value))
		return false;
	const FloatBinding* binding = FindFloat(name);
	if (binding)
		*binding->value = std::clamp(value, binding->min_value, binding->max_value);
	return !!binding;
}

bool GetBool(LPCSTR name, bool& value)
{
	const BoolBinding* binding = FindBool(name);
	if (binding)
		value = *binding->value;
	return !!binding;
}

bool SetBool(LPCSTR name, bool value)
{
	BoolBinding* binding = FindBool(name);
	if (binding)
	{
		*binding->value = value;
		binding->console_value = value;
	}
	return !!binding;
}

void ApplyPreset(int preset)
{
	if (preset < kPresetOff || preset > kDefaultPreset)
	{
		Msg("! bodycam_preset %d rejected: valid presets are %d..%d", preset, kPresetOff, kDefaultPreset);
		return;
	}
	g_config = kDefaults;

	if (preset != kDefaultPreset)
	{
		for (bool* enable : g_preset_features)
			*enable = preset != kPresetOff;
		for (const PresetFloat& entry : g_preset_floats)
			*entry.value = preset == kPresetOff ? entry.off : entry.balanced;
	}
	SyncConsoleMirrors();
	Msg("* bodycam_preset %d applied", preset);
}
} // namespace Bodycam
