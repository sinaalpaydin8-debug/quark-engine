// The engine side of the Classic bodycam for the local actor: gathers the
// frame input, applies the composed view, eases the movement and smooths the
// mouse. Ported to QUARK-ENGINE from asuparabekon/xray-monolith-bodycam.
#include "stdafx.h"
#include "GamePersistent.h"
#include "Actor.h"
#include "ActorCondition.h"
#include "ActorEffector.h"
#include "../xrEngine/CameraBase.h"
#include "../xrEngine/xr_input.h"
#include "Weapon.h"
#include "WeaponKnife.h"
#include "Inventory.h"
#include "level.h"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "UIGameCustom.h"
#include "xr_level_controller.h"
#include "bodycam_settings.h"
#include "bodycam_reference/reference_movement.h"
#include <algorithm>

extern bool g_bDisableAllInput;
extern u32 hud_adj_mode;
extern float g_fov;

namespace
{
// The leg cycle makes no steps in these states.
constexpr u32 kNoStrideStates = mcJump | mcFall | mcLanding | mcLanding2 | mcClimb;
// The feet are off the ground in these states; a landing is on the ground.
constexpr u32 kOffGroundStates = mcJump | mcFall | mcClimb;

std::uint32_t ConvertMoveFlags(u32 mstate)
{
	std::uint32_t flags = 0;
	if (mstate & mcFwd)
		flags |= Bodycam::smfForward;
	if (mstate & mcBack)
		flags |= Bodycam::smfBack;
	if (mstate & mcLStrafe)
		flags |= Bodycam::smfLeft;
	if (mstate & mcRStrafe)
		flags |= Bodycam::smfRight;
	if (mstate & mcCrouch)
		flags |= Bodycam::smfCrouch;
	if (mstate & mcSprint)
		flags |= Bodycam::smfSprint;
	if (mstate & mcFall)
		flags |= Bodycam::smfFall;
	if (mstate & mcJump)
		flags |= Bodycam::smfJump;
	return flags;
}

CWeapon* ActiveWeapon(const CActor& actor)
{
	return actor.inventory().ActiveItem() ? actor.inventory().ActiveItem()->cast_weapon() : nullptr;
}

Bodycam::AdsState ReadAdsState(const CActor& actor)
{
	const CWeapon* weapon = ActiveWeapon(actor);
	if (!weapon)
		return {};
	return Bodycam::ResolveAdsState(weapon->IsZoomed(), weapon->GetZRotatingFactor());
}

// The footstep camera's wall check: static geometry only, the actor excluded.
class ActorCameraRigHost final : public Bodycam::CameraRigHost
{
public:
	explicit ActorCameraRigHost(CActor& actor) : m_actor(actor) {}

	std::optional<float> HorizontalClearance(const Fvector& origin, const Fvector& direction, float max_distance) override
	{
		collide::rq_result trace;
		if (!Level().ObjectSpace.RayPick(origin, direction, max_distance, collide::rqtStatic, trace, &m_actor))
			return std::nullopt;
		return float(trace.range);
	}

private:
	CActor& m_actor;
};
} // namespace

BodycamReference::GaitSpeedAnchors CActor::BodycamGaitAnchors() const
{
	const u32 state = mstate_real;
	const bool crouched = !!(state & mcCrouch);
	const bool aiming = IsZoomAimingMode();
	const BodycamReference::SpeedState flags{ true, aiming, !!(state & mcBack), crouched, false, !!(state & (mcLStrafe | mcRStrafe)) };
	// The current coefficients include GAMMA script buffs, weight and mods.
	const BodycamReference::SpeedCoefficients speeds{ m_fWalkAccel, m_fRunFactor, m_fRunBackFactor, m_fWalkBackFactor, m_fCrouchFactor,
		m_fSprintFactor, m_fWalk_StrafeFactor, m_fRun_StrafeFactor, m_fSprint_StrafeFactor };
	return BodycamReference::GaitAnchors(speeds, flags, BodycamReference::ReferenceMoveSpeed(crouched, aiming, false),
		BodycamReference::ReferenceMoveSpeed(crouched, aiming, true));
}

void CActor::cam_BodycamReset(const CCameraBase* camera)
{
	m_bodycam.Reset(camera, ReadAdsState(*this).blend);
}

// Displays the composed view. The camera manager keeps the aim camera, so
// shots, scripts and the HUD still work from where the weapon points.
bool CActor::cam_BodycamApply(const CCameraBase* camera, float viewport_near)
{
	const Bodycam::RuntimeConfig& config = Bodycam::GetConfig();
	if (!Bodycam::AnyEffectEnabled() || !g_Alive() || m_holder || m_FPCam || cam_freelook != eflDisabled)
	{
		cam_BodycamReset(camera);
		return false;
	}

	const u32 state = MovingState();
	Bodycam::ActorFrame frame;
	Bodycam::CameraRigInput& view = frame.camera;
	view.frame = Device.dwFrame;
	view.apply = true;
	camera->vDirection.getHP(view.aim_yaw, view.aim_pitch);
	view.dt = Device.fTimeDelta;
	view.paused = !!Device.Paused();
	view.ads = ReadAdsState(*this);
	// Through a PiP scope the main view stays wide, so the lens picture's field of view sets how much the lag shrinks.
	const bool pip = Device.true_pip_on && Device.m_SecondViewport.IsSVPActive();
	const float view_fov = pip ? currentFOV(true) : camera->f_fov;
	view.zoom_share = view.ads.active ? Bodycam::ZoomViewShare(view_fov / g_fov) : 1.f;
	view.strafe = ((state & mcRStrafe) ? 1. : 0.) - ((state & mcLStrafe) ? 1. : 0.);
	view.leaning = !!(state & (mcLLookout | mcRLookout));
	view.sprinting = !!(state & mcSprint);

	CPHMovementControl* movement = character_physics_support()->movement();
	movement->GetCharacterVelocity(view.velocity);
	view.grounded = movement->Environment() != CPHMovementControl::peInAir && !(state & kOffGroundStates);
	const float planar_speed = _sqrt(view.velocity.x * view.velocity.x + view.velocity.z * view.velocity.z);
	view.reference_speed = BodycamReference::ReferenceEquivalentSpeed(planar_speed, BodycamGaitAnchors());
	float phase;
	if (config.footstep.enable && ((state & mcAnyMove) || m_bodycam_brake.active) && !(state & kNoStrideStates) && foot_phase(phase))
		view.foot_phase = phase;
	view.effector.set(Cameras().Right(), Cameras().Up(), Cameras().Direction(), Cameras().Position());

	const CWeapon* weapon = ActiveWeapon(*this);
	frame.move_flags = ConvertMoveFlags(state);
	frame.accelerated = isActorAccelerated(state, view.ads.active);
	frame.weapon_lowered = is_safemode();
	frame.combat = m_sndShockEffector && m_sndShockEffector->InWork();
	frame.firearm_equipped = weapon && !smart_cast<const CWeaponKnife*>(weapon);
	view.armed = frame.firearm_equipped;
	frame.weapon_mass = weapon ? weapon->Weight() : 0.f;
	frame.stamina = conditions().GetPower();

	ActorCameraRigHost host(*this);
	const Bodycam::CameraComposition& composition = m_bodycam.Update(frame, host);
	if (!composition.composes || !_valid(composition.view))
		return false;
	Cameras().ApplyDeviceView(composition.view, viewport_near);
	return true;
}

bool CActor::cam_BodycamHudShare(Fvector& offset, Fmatrix& roll) const
{
	return m_bodycam.CameraRig().HudShare(Device.dwFrame, offset, roll);
}

bool CActor::cam_BodycamFootstepComposed() const
{
	Fvector offset;
	Fmatrix roll;
	return Bodycam::FootstepCameraEnabled() && cam_BodycamHudShare(offset, roll);
}

bool CActor::cam_BodycamViewComposed() const
{
	Fmatrix view;
	return m_bodycam.CameraRig().ComposedView(Device.dwFrame, view) || m_bodycam.CameraRig().ComposedView(Device.dwFrame - 1, view);
}

bool CActor::cam_BodycamHudOffset(Fvector& pos, Fvector& rot) const
{
	return m_bodycam.GetHudOffset(pos, rot);
}

void CActor::cam_BodycamNotifyShot()
{
	if (this == Level().CurrentEntity())
		m_bodycam.NotifyShot(1.f, ReadAdsState(*this).active);
}

// Movement Inertia: eases the acceleration g_cl_CheckControls computed.
void CActor::BodycamUpdateMovement(Fvector& control_accel, float dt)
{
	const Bodycam::MovementInertiaSettings& settings = Bodycam::GetConfig().movement_inertia;
	Bodycam::MovementInertiaInput input;
	input.dt = dt;
	input.move_flags = mstate_real;
	input.ads = IsZoomAimingMode();
	input.target_accel.set(control_accel);
	const Bodycam::MovementInertiaOutput response = Bodycam::UpdateMovementInertia(settings, m_bodycam_inertia, input);
	control_accel.set(response.accel);
	m_bodycam.SetMovementSpeed(response.filtered_speed, response.speed_fraction);

	if (!settings.enable)
	{
		m_bodycam_brake.active = false;
		return;
	}
	Fvector velocity;
	character_physics_support()->movement()->GetCharacterVelocity(velocity);
	velocity.y = 0.f;
	Bodycam::BrakingInput braking;
	braking.moving = !!(mstate_real & mcAnyMove);
	braking.was_moving = !!(mstate_old & mcAnyMove);
	braking.airborne_or_climbing = !!(mstate_real & kNoStrideStates);
	braking.grounded = is_on_ground();
	braking.speed = velocity.magnitude();
	braking.forward = velocity.dotproduct(XFORM().k);
	braking.right = velocity.dotproduct(XFORM().i);
	braking.run_speed = float(BodycamGaitAnchors().engineRun);
	Bodycam::UpdateBrakingStride(m_bodycam_brake, braking);
}

void CActor::BodycamResetMovement()
{
	m_bodycam_inertia = {};
	m_bodycam.SetMovementSpeed(0.f, 0.f);
	m_bodycam_brake.active = false;
}

// Mouse smoothing: the look input IR_OnMouseMove queues, applied once per camera frame.
bool CActor::BodycamMouseSmoothing()
{
	const Bodycam::MouseSmoothingSettings& settings = Bodycam::GetConfig().mouse_smoothing;
	return settings.enable && settings.time_ms > 0.f && Bodycam::AnyEffectEnabled() && !Remote() && g_Alive() && IsFocused() && !m_holder &&
		!hud_adj_mode && cam_active == eacFirstEye && cam_freelook == eflDisabled && Device.b_is_Active && !Device.Paused() &&
		!g_bDisableAllInput && pInput->CurrentIR() == &Level() && (!CurrentGameUI() || !CurrentGameUI()->TopInputReceiver());
}

void CActor::BodycamMouseLook(float yaw, float pitch)
{
	CCameraBase* camera = cam_Active();
	const float old_yaw = camera->yaw;
	const float old_pitch = camera->pitch;
	if (yaw)
		camera->Move(yaw < 0.f ? kLEFT : kRIGHT, _abs(yaw));
	if (pitch)
		camera->Move(pitch > 0.f ? kUP : kDOWN, _abs(pitch));
	// The turn the camera took: a push against the pitch limit is no look speed.
	m_bodycam.AddMouseLookDelta(angle_difference_signed(camera->yaw, old_yaw), angle_difference_signed(camera->pitch, old_pitch));
}

void CActor::BodycamUpdateMouse()
{
	if (!BodycamMouseSmoothing())
	{
		m_bodycam_mouse.Reset(Device.dwFrame);
		return;
	}
	Bodycam::MouseDelta delta;
	if (m_bodycam_mouse.Step(Device.dwFrame, Device.fTimeDelta, Bodycam::GetConfig().mouse_smoothing.time_ms * .001, delta))
		BodycamMouseLook(float(delta.yaw), float(delta.pitch));
}
