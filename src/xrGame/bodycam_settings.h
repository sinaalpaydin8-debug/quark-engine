#pragma once

#include "bodycam_camera_rig.h"
#include "bodycam_simulation.h"

namespace Bodycam
{
// Each feature owns one settings struct with its own enable flag. The
// simulation features live in SimulationSettings (bodycam_simulation.h), the
// camera features in bodycam_camera_rig.h.

struct MovementInertiaSettings
{
	bool enable = true;
	bool disable_ads = true;
	float accel_time = 0.30f; // Seconds to reach the target speed.
	float decel_time = 0.40f;
	float turn_response = 0.45f; // Extra time for a reversal, as a share of the time.
	float stop_response = 0.50f; // Scale on the time of a full stop.
	float sprint_speed_scale = 1.f; // Divides the acceleration time while sprinting.
};

// Two independent arm handling features.
struct HandlingSettings
{
	bool directional_weapon_inertia = true; // The elbows settle after mouse movement.
	bool movement_linked_handling = true; // The weapon moves with acceleration, stops and footsteps.
};

struct MouseSmoothingSettings
{
	bool enable = false; // It delays the aim.
	float time_ms = 30.5f; // Low-pass response time; zero bypasses smoothing.
};

struct RuntimeConfig
{
	// Classic features.
	SimulationSettings sim; // Sprint sway, lowering, fire impulse, arm IK.
	CameraDecouplingSettings camera;
	HeadMotionSettings head;
	FootstepCameraSettings footstep;
	MouseSmoothingSettings mouse_smoothing;
	MovementInertiaSettings movement_inertia;
	HandlingSettings handling;
	// The engine slows the mouse by the scope's magnification. Share of that slowdown given back: 0 stock, 1 none left.
	float zoom_sensitivity = 0.5f;
};

// Field of view, as a share of the player's own, that plain aiming reaches. Only narrower views count as zoomed.
constexpr float kPlainAimFov = 0.75f;
// The mouse scale the engine derives from the field of view, with the zoom slowdown eased.
float ZoomMouseScale(float fov_share);
// 1 for plain aiming, falling with the magnification.
float ZoomViewShare(float fov_share);

struct FloatBinding
{
	LPCSTR name;
	LPCSTR console_name;
	float* value;
	float default_value;
	float min_value;
	float max_value;
};

struct BoolBinding
{
	LPCSTR name;
	LPCSTR console_name;
	bool* value;
	bool default_value;
	// The engine's console reads integers; this mirrors value for it.
	int console_value;
};

RuntimeConfig& GetConfig();
const FloatBinding* GetFloatBindings(u32& count);
BoolBinding* GetBoolBindings(u32& count);
void DumpConfigBindings();
bool FootstepCameraEnabled();
// One toggle: the sprint start presentation and the sprint camera sway.
bool SprintTransitionEnabled();
bool AnyEffectEnabled();
// 0 off, 1 balanced, 2 the shipped defaults.
constexpr int kDefaultPreset = 2;
void ApplyPreset(int preset);
bool GetFloat(LPCSTR name, float& value);
bool SetFloat(LPCSTR name, float value);
bool GetBool(LPCSTR name, bool& value);
bool SetBool(LPCSTR name, bool value);
} // namespace Bodycam
