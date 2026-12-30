#include "stdafx.h"
#include "bodycam_hud_arms.h"
#include "bodycam_simulation.h"
#include "player_hud.h"
#include "Weapon.h"
#include "Actor.h"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "bodycam_settings.h"
#include "bodycam_math.h"
#include "Level.h"
#include "bodycam_camera.h"
#include "bodycam_reference/constants.h"
#include "bodycam_reference/camera_presentation.h"
#include "bodycam_reference/transform.h"
#include "bodycam_reference/arm_chain.h"
#include "bodycam_reference/classic_reach.h"
#include "bodycam_reference/classic_sway.h"
#include "bodycam_reference/classic_arm_settle.h"
#include "classic_handling.h"
#include "../xrEngine/CameraBase.h"
#include "../Include/xrRender/KinematicsAnimated.h"
#include "bodycam_authored_key.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>

namespace Bodycam
{
namespace
{
enum ArmSide
{
	kRightArm,
	kLeftArm,
	kArmCount
};

struct HudArmChain
{
	u16 clavicle = BI_NONE;
	u16 upperarm = BI_NONE;
	u16 forearm = BI_NONE;
	u16 twist = BI_NONE;
	u16 hand = BI_NONE;
	Fvector authored_pole = { 0.f, 0.f, 0.f };
	bool authored_pole_valid = false;

	// The bones the solver needs; the clavicle and the twist bone are optional.
	bool Solvable() const { return upperarm != BI_NONE && forearm != BI_NONE && hand != BI_NONE; }
};

// How far a weapon's own walk animation moves the gun and the arm joints over
// the whole clip, measured from the motion's keys when the clip first plays.
struct AuthoredMotionProfile
{
	bool valid = false; // False when the clip lacks a bone the measurement needs.
	u32 sample_count = 0; // Keys measured.
	AuthoredMotionMetrics metrics;
	AuthoredMotionGains gains;
};

// Walking response below which the walk motion is not followed.
constexpr float kProfileMinimumMovement = 0.001f;

// The phase follower. Phases are cycles (0..1), rates are cycles per second.
// An observed rate above the larger of these is an animation restart and is ignored.
constexpr float kRestartRateFloor = 2.5f;
constexpr float kPhaseRateOutlierScale = 2.f; // Times the followed rate.
constexpr float kPhaseRateResponse = 8.f; // 1/s
// The followed phase moves toward the observed one by at most the larger of these per frame.
constexpr float kMinimumPhaseCorrection = 0.002f;
constexpr float kPhaseCorrectionShare = 0.25f; // Share of the frame's own phase step.

float WrapCycle(float value)
{
	return value - std::floor(value);
}

float SignedCycleDelta(float value)
{
	if (value > 0.5f)
		return value - 1.f;
	if (value < -0.5f)
		return value + 1.f;
	return value;
}

// Follows the phase of the playing hand motion at a smoothed rate, so the
// motion added on top of it does not jump when the animation does.
struct AuthoredPhaseFollower
{
	float phase = 0.f;
	float observed_phase = 0.f;
	float rate = 0.f;
	bool valid = false;

	void Update(float observed, float step_time)
	{
		observed = WrapCycle(observed);
		if (!valid)
		{
			phase = observed;
			observed_phase = observed;
			rate = 0.f;
			valid = true;
			return;
		}

		const float observed_delta = SignedCycleDelta(observed - observed_phase);
		observed_phase = observed;
		if (step_time > EPS_S && observed_delta >= 0.f)
		{
			const float observed_rate = observed_delta / step_time;
			const float restart_rate = std::max(kRestartRateFloor, rate * kPhaseRateOutlierScale);
			if (rate < EPS_S || observed_rate <= restart_rate)
			{
				const float rate_alpha = 1.f - std::exp(-kPhaseRateResponse * step_time);
				rate += (observed_rate - rate) * rate_alpha;
			}
		}

		float predicted = phase + rate * step_time;
		predicted = WrapCycle(predicted);
		const float phase_error = SignedCycleDelta(observed - predicted);
		const float correction_limit = std::max(kMinimumPhaseCorrection, rate * step_time * kPhaseCorrectionShare);
		phase = predicted + std::clamp(phase_error, -correction_limit, correction_limit);
		phase = WrapCycle(phase);
	}
};

u16 ResolveArmBone(IKinematics* model, LPCSTR primary, LPCSTR fallback)
{
	const u16 primary_id = model->LL_BoneID(primary);
	return primary_id != BI_NONE ? primary_id : model->LL_BoneID(fallback);
}

// Weight change per second.
constexpr float kProfileFadeOutSpeed = 6.f;
constexpr float kProfileReadyFadeInSpeed = 2.5f;
constexpr float kControllerEnterSpeed = 10.f;
constexpr float kControllerExitSpeed = 14.f;
// The shoulders turn no faster than this (radians per second).
constexpr double kChainMaxTurnSpeed = 12.;
// The shoulders answer the camera's turn partly at once instead of only easing in behind it.
constexpr double kChainShoulderResponse = .5;
// A weight below this is treated as zero.
constexpr float kIdleWeight = 0.0001f;
// Metres kept between the wrist and the fully stretched or fully folded arm.
constexpr float kReachMargin = 0.0001f;
// Squared metres; a smaller handling offset is not applied.
constexpr float kMinimumHandlingOffsetSq = 1e-12f;
// CameraPovFromWorld wants a field of view; the rotation it returns does not depend on it.
constexpr double kControlFov = 90.;

Fvector BonePosition(IKinematics* K, u16 bone_id)
{
	return K->LL_GetBoneInstance(bone_id).mTransform.c;
}

void SetBoneTransform(IKinematics* K, u16 bone_id, const Fmatrix& transform)
{
	CBoneInstance& bone = K->LL_GetBoneInstance(bone_id);
	bone.mTransform.set(transform);
	bone.mRenderTransform.mul_43(bone.mTransform, K->LL_GetData(bone_id).m2b_transform);
}

void RotateBoneTowardChild(IKinematics* K, u16 bone_id, const Fvector& old_child, const Fvector& new_origin, const Fvector& new_child)
{
	Fmatrix transform = K->LL_GetBoneInstance(bone_id).mTransform;
	Fvector old_dir;
	old_dir.sub(old_child, transform.c);
	Fvector new_dir;
	new_dir.sub(new_child, new_origin);
	if (old_dir.magnitude() < EPS_S || new_dir.magnitude() < EPS_S)
		return;
	old_dir.normalize();
	new_dir.normalize();

	const float dot = old_dir.dotproduct(new_dir);
	Fvector axis;
	axis.crossproduct(old_dir, new_dir);
	const float cross_magnitude = axis.magnitude();
	const float angle = std::atan2(cross_magnitude, dot);

	Fmatrix rotation;
	rotation.identity();
	if (cross_magnitude > EPS_S)
	{
		axis.mul(1.f / cross_magnitude);
		rotation.rotation(axis, angle);
	}
	else if (dot < 0.f)
	{
		axis.crossproduct(old_dir, Fvector().set(0.f, 1.f, 0.f));
		if (axis.magnitude() < EPS_S)
			axis.crossproduct(old_dir, Fvector().set(1.f, 0.f, 0.f));
		axis.normalize_safe();
		rotation.rotation(axis, angle);
	}

	transform.mulA_43(rotation);
	transform.c.set(new_origin);
	SetBoneTransform(K, bone_id, transform);
}

// The joint of a two-bone chain, bent toward current_joint.
Fvector SolveArmJoint(const Fvector& start, const Fvector& end, const Fvector& current_joint, float first_length, float second_length)
{
	Fvector line;
	line.sub(end, start);
	const float distance = line.magnitude();
	if (distance < EPS_S)
		return current_joint;
	line.mul(1.f / distance);

	const float along = (first_length * first_length - second_length * second_length + distance * distance) / (2.f * distance);
	const float height = _sqrt(std::max(first_length * first_length - along * along, 0.f));
	Fvector center;
	center.mad(start, line, along);
	Fvector radial;
	radial.sub(current_joint, center);
	radial.mad(line, -radial.dotproduct(line));
	if (radial.magnitude() < EPS_S)
	{
		radial.crossproduct(line, Fvector().set(0.f, 1.f, 0.f));
		if (radial.magnitude() < EPS_S)
			radial.crossproduct(line, Fvector().set(1.f, 0.f, 0.f));
	}
	radial.normalize_safe();
	center.mad(radial, height);
	return center;
}

Fmatrix RotationAboutPivot(const Fvector& pivot, const Fmatrix& rotation)
{
	Fvector rotated_pivot = pivot;
	rotation.transform_dir(rotated_pivot);
	Fmatrix delta = rotation;
	delta.c.sub(pivot, rotated_pivot);
	return delta;
}

Fvector CalculateFireAxis(
	IKinematics* hands, u16 anchor_id, const Fvector& item_position, const Fvector& item_rotation_degrees, const Fvector& fire_direction)
{
	const Fmatrix& anchor = hands->LL_GetBoneInstance(anchor_id).mTransform;
	Fvector item_rotation = item_rotation_degrees;
	item_rotation.mul(PI / 180.f);
	Fmatrix item_offset;
	item_offset.setHPB(item_rotation.x, item_rotation.y, item_rotation.z);
	item_offset.translate_over(item_position);

	Fmatrix item_transform;
	item_transform.mul_43(anchor, item_offset);
	Fvector axis = fire_direction;
	item_transform.transform_dir(axis);
	if (axis.magnitude() < EPS_S)
		axis.set(anchor.k);
	axis.normalize_safe();
	return axis;
}

Fmatrix ExtractTwistRotation(const Fmatrix& rotation, const Fvector& axis)
{
	Fquaternion source;
	source.set(rotation);
	source.normalize();
	const float projection = source.x * axis.x + source.y * axis.y + source.z * axis.z;
	Fquaternion twist;
	twist.set(source.w, axis.x * projection, axis.y * projection, axis.z * projection);
	if (twist.magnitude() < EPS_S)
		twist.identity();
	else
		twist.normalize();

	Fmatrix result;
	result.rotation(twist);
	return result;
}

Fmatrix ConvertModelDelta(const Fmatrix& source_to_world, const Fmatrix& target_to_world, const Fmatrix& source_delta)
{
	Fmatrix world_to_source;
	world_to_source.invert(source_to_world);
	Fmatrix world_delta;
	world_delta.mul_43(source_to_world, source_delta);
	world_delta.mulB_43(world_to_source);

	Fmatrix world_to_target;
	world_to_target.invert(target_to_world);
	Fmatrix target_delta;
	target_delta.mul_43(world_to_target, world_delta);
	target_delta.mulB_43(target_to_world);
	return target_delta;
}

void TransformBone(IKinematics* K, u16 bone_id, const Fmatrix& delta)
{
	Fmatrix transformed;
	transformed.mul_43(delta, K->LL_GetBoneInstance(bone_id).mTransform);
	SetBoneTransform(K, bone_id, transformed);
}

bool IsHandDescendant(IKinematics* K, u16 bone_id, u16 hand)
{
	for (u16 current = bone_id; current != BI_NONE; current = K->LL_GetData(current).GetParentID())
		if (current == hand)
			return true;
	return false;
}

// Moves the hand and its fingers by delta, with the hand ending at target_hand.
void TransformHandHierarchy(IKinematics* K, u16 hand, const Fmatrix& delta, const Fvector& target_hand)
{
	Fvector rigid_target = BonePosition(K, hand);
	delta.transform_tiny(rigid_target);
	Fvector correction;
	correction.sub(target_hand, rigid_target);
	for (u16 bone_id = 0; bone_id < K->LL_BoneCount(); ++bone_id)
	{
		if (!IsHandDescendant(K, bone_id, hand))
			continue;
		Fmatrix transformed;
		transformed.mul_43(delta, K->LL_GetBoneInstance(bone_id).mTransform);
		transformed.c.add(correction);
		SetBoneTransform(K, bone_id, transformed);
	}
}

// What one arm solve needs of the arm chain.
struct ArmChainSolve
{
	Fmatrix body = Fidentity; // The shoulders following the displayed camera, a motion in the model's space.
	float shrug_max = 0.f; // Radians.
	float softness = 0.f; // Metres before full reach where the shrug starts.
};

// Moves the hand by hand_delta to target_hand, as far as the arm reaches, and
// bends the elbow toward pole_elbow. With the arm chain the clavicle and the upper
// arm first move with the body, the clavicle turns toward a hand the arm can
// barely reach, and only a hand still out of reach slides the shoulder along the
// reach line.
void SolveArmToHand(IKinematics* K, const HudArmChain& arm, const Fvector& target_hand, const Fvector& pole_elbow,
	const Fmatrix& hand_delta, ArmChainSolve* chain = nullptr)
{
	Fvector shoulder = BonePosition(K, arm.upperarm);
	const Fvector elbow = BonePosition(K, arm.forearm);
	const Fvector hand_pos = BonePosition(K, arm.hand);
	const bool has_twist = arm.twist != BI_NONE;
	const Fvector twist_pos = has_twist ? BonePosition(K, arm.twist) : elbow;
	const float upper_length = shoulder.distance_to(elbow);
	const float forearm_length = elbow.distance_to(hand_pos);
	const float max_reach = std::max(upper_length + forearm_length - kReachMargin, kReachMargin);
	const float min_reach = _abs(upper_length - forearm_length) + kReachMargin;

	// The elbow as the upper arm's frame carries it, before the solve turns that frame.
	Fvector carried_elbow = elbow;
	if (chain)
	{
		Fmatrix motion = chain->body;
		Fvector moved;
		motion.transform_tiny(moved, shoulder);
		if (arm.clavicle != BI_NONE)
		{
			Fvector pivot = BonePosition(K, arm.clavicle);
			motion.transform_tiny(pivot);
			Fvector lever, line, axis;
			lever.sub(moved, pivot);
			line.sub(target_hand, moved);
			axis.crossproduct(lever, line);
			const float lever_length = lever.magnitude();
			const float wanted = line.magnitude();
			const float gain = lever_length > EPS_S && wanted > EPS_S ? axis.magnitude() / (lever_length * wanted) : 0.f;
			const double shortfall = wanted - BodycamReference::ArmSoftReach(wanted, max_reach, chain->softness);
			const float angle = float(BodycamReference::ArmShrugAngle(shortfall, lever_length, gain, chain->shrug_max));
			// Turning about lever x line carries the shoulder toward the hand.
			if (angle > 0.f && axis.magnitude() > EPS_S)
			{
				axis.normalize();
				Fmatrix turn;
				turn.rotation(axis, angle);
				motion.mulA_43(RotationAboutPivot(pivot, turn));
				motion.transform_tiny(moved, shoulder);
			}
		}
		Fvector line;
		line.sub(target_hand, moved);
		const float length = line.magnitude();
		if (length > EPS_S)
			motion.c.mad(line, 1.f - std::clamp(length, min_reach, max_reach) / length);
		if (arm.clavicle != BI_NONE)
			TransformBone(K, arm.clavicle, motion);
		TransformBone(K, arm.upperarm, motion);
		motion.transform_tiny(carried_elbow, elbow);
		shoulder = BonePosition(K, arm.upperarm);
	}

	Fvector solved_hand = target_hand;
	Fvector reach;
	reach.sub(solved_hand, shoulder);
	const float reach_length = reach.magnitude();
	if (reach_length > EPS_S && (reach_length > max_reach || reach_length < min_reach))
	{
		reach.mul(1.f / reach_length);
		reach.mul(std::clamp(reach_length, min_reach, max_reach));
		solved_hand.add(shoulder, reach);
	}

	const Fvector solved_elbow = SolveArmJoint(shoulder, solved_hand, pole_elbow, upper_length, forearm_length);
	RotateBoneTowardChild(K, arm.upperarm, carried_elbow, shoulder, solved_elbow);
	RotateBoneTowardChild(K, arm.forearm, hand_pos, solved_elbow, solved_hand);

	if (has_twist)
	{
		Fvector old_forearm;
		old_forearm.sub(hand_pos, elbow);
		const float old_length_sq = old_forearm.square_magnitude();
		float twist_fraction = 0.f;
		if (old_length_sq > EPS_S)
		{
			Fvector old_twist;
			old_twist.sub(twist_pos, elbow);
			twist_fraction = std::clamp(old_twist.dotproduct(old_forearm) / old_length_sq, 0.f, 1.f);
		}
		Fvector solved_twist;
		solved_twist.lerp(solved_elbow, solved_hand, twist_fraction);
		RotateBoneTowardChild(K, arm.twist, hand_pos, solved_twist, solved_hand);
	}

	TransformHandHierarchy(K, arm.hand, hand_delta, solved_hand);
}

// The elbow pole of the weapon's own animation, smoothed by the walking
// response: weight 0 follows the animation, a larger weight follows the filter.
Fvector FilterAuthoredArmPole(HudArmChain& arm, const Fvector& current, float weight, float response, float dt)
{
	if (!arm.authored_pole_valid || weight < kIdleWeight)
	{
		arm.authored_pole.set(current);
		arm.authored_pole_valid = true;
		return current;
	}

	const float alpha = 1.f - std::exp(-response * dt);
	Fvector filtered;
	filtered.lerp(arm.authored_pole, current, alpha);
	arm.authored_pole.set(filtered);
	Fvector result;
	result.lerp(current, filtered, weight);
	return result;
}

float RotationDistance(const Fmatrix& reference, const Fmatrix& current)
{
	Fmatrix inverse;
	inverse.invert(reference);
	Fmatrix delta;
	delta.mul_43(inverse, current);
	const float cosine = std::clamp((delta.i.x + delta.j.y + delta.k.z - 1.f) * 0.5f, -1.f, 1.f);
	return std::acos(cosine);
}

float TranslationDistance(const Fmatrix& reference, const Fmatrix& current)
{
	return reference.c.distance_to(current.c);
}

// The largest distance between any two samples: radians between rotations or metres between positions.
template <typename Distance>
float SampleExtent(const xr_vector<Fmatrix>& samples, Distance distance)
{
	float extent = 0.f;
	for (size_t a = 0; a < samples.size(); ++a)
		for (size_t b = a + 1; b < samples.size(); ++b)
			extent = std::max(extent, distance(samples[a], samples[b]));
	return extent;
}

// The child's transform relative to the parent at one moment of a motion.
bool AuthoredRelativeTransform(IKinematicsAnimated* model, MotionID motion, const CBlend& moment, u16 parent, u16 child, Fmatrix& result)
{
	if (parent == BI_NONE || child == BI_NONE)
		return false;
	Fmatrix parent_inverse;
	parent_inverse.invert(BodycamAuthoredBoneTransform(model, motion, moment, parent));
	result.mul_43(parent_inverse, BodycamAuthoredBoneTransform(model, motion, moment, child));
	return true;
}

// Measures the walk clip at each of its keys: the lead bone in model space on the right-arm model, and each
// arm joint relative to its parent on its own model, as the clip plays on both.
AuthoredMotionProfile MeasureAuthoredMotion(IKinematicsAnimated* const (&models)[kArmCount], const HudArmChain (&arms)[kArmCount],
	u16 lead_bone, MotionID motion)
{
	AuthoredMotionProfile profile;
	const u32 key_count = models[kRightArm]->LL_GetMotion(motion, lead_bone)->get_count();
	if (!key_count)
		return profile;
	xr_vector<Fmatrix> lead;
	xr_vector<Fmatrix> wrist[kArmCount], forearm[kArmCount], upperarm[kArmCount];
	for (u32 key = 0; key < key_count; ++key)
	{
		CBlend moment{};
		moment.timeCurrent = float(key) / SAMPLE_FPS;
		lead.push_back(BodycamAuthoredBoneTransform(models[kRightArm], motion, moment, lead_bone));
		for (unsigned side = 0; side < kArmCount; ++side)
		{
			const HudArmChain& arm = arms[side];
			Fmatrix sample[3];
			if (!AuthoredRelativeTransform(models[side], motion, moment, arm.forearm, arm.hand, sample[0]) ||
				!AuthoredRelativeTransform(models[side], motion, moment, arm.upperarm, arm.forearm, sample[1]) ||
				!AuthoredRelativeTransform(models[side], motion, moment, arm.clavicle, arm.upperarm, sample[2]))
				return profile;
			wrist[side].push_back(sample[0]);
			forearm[side].push_back(sample[1]);
			upperarm[side].push_back(sample[2]);
		}
	}

	const auto arm_extent = [](const xr_vector<Fmatrix> (&samples)[kArmCount])
	{
		return std::max(SampleExtent(samples[kRightArm], RotationDistance), SampleExtent(samples[kLeftArm], RotationDistance));
	};
	profile.metrics.lead_rotation = SampleExtent(lead, RotationDistance);
	profile.metrics.lead_translation = SampleExtent(lead, TranslationDistance);
	profile.metrics.wrist_rotation = arm_extent(wrist);
	profile.metrics.forearm_rotation = arm_extent(forearm);
	profile.metrics.upperarm_rotation = arm_extent(upperarm);
	profile.gains = CalculateAuthoredMotionGains(profile.metrics);
	profile.sample_count = key_count;
	profile.valid = true;
	return profile;
}

// The movement weight outlasts the walk: the idle clip that follows it is not a gait.
bool PlaysGait(const attachable_hud_item& item)
{
	const shared_str& alias = item.m_active_hand_alias;
	return alias.size() && (strstr(*alias, "moving") || strstr(*alias, "sprint"));
}

// The phase (0..1) of the item's hand motion when it plays; its key is item->m_active_hand_motion.
bool ReadActiveHandMotion(IKinematicsAnimated* model, const attachable_hud_item* item, float& phase)
{
	if (!model || !item || !item->m_active_hand_blend || !item->m_active_hand_motion.valid())
		return false;

	const u16 part_count = model->partitions().count();
	for (u16 part = 0; part < part_count; ++part)
	{
		const u32 blend_count = model->LL_PartBlendsCount(part);
		for (u32 blend_index = 0; blend_index < blend_count; ++blend_index)
		{
			CBlend* blend = model->LL_PartBlend(part, blend_index);
			if (blend != item->m_active_hand_blend)
				continue;
			if (!blend->playing || blend->motionID != item->m_active_hand_motion || blend->timeTotal <= EPS_S)
				return false;
			phase = std::clamp(blend->timeCurrent / blend->timeTotal, 0.f, 1.f);
			return true;
		}
	}
	return false;
}

// The weapon states in which the controllers move the hands; in every other
// state, and during a script animation, the authored animation owns them.
bool AllowsControllerLayer(CWeapon* weapon, u8 script_anim_part)
{
	if (!weapon || script_anim_part != u8(-1))
		return false;

	switch (weapon->GetState())
	{
	case CWeapon::eIdle:
	case CWeapon::eFire:
	case CWeapon::eFire2:
	case CWeapon::eAimStart:
	case CWeapon::eAimEnd:
		return true;
	default:
		return false;
	}
}

void ClearAuthoredPoles(HudArmChain (&arms)[kArmCount])
{
	for (HudArmChain& arm : arms)
		arm.authored_pole_valid = false;
}

// The camera frame of the first-person camera, in world space. The axes are
// the camera's own and are not orthonormalised.
Fmatrix EyeFrame(const CCameraBase& camera)
{
	Fmatrix eye;
	eye.identity();
	eye.k = camera.vDirection;
	eye.j = camera.vNormal;
	eye.i.crossproduct(eye.j, eye.k);
	eye.c = camera.vPosition;
	return eye;
}

BodycamReference::Vector ToVector(const Fvector& value)
{
	return { value.x, value.y, value.z };
}

BodycamReference::Vector Position(const BodycamReference::Matrix& matrix)
{
	return { matrix[12], matrix[13], matrix[14] };
}

BodycamReference::Matrix ReferenceFromEngine(const BodycamReference::EngineBasis& basis, const Fmatrix& matrix)
{
	return basis.ToReference(ToRows(matrix));
}

Fmatrix EngineFromReference(const BodycamReference::EngineBasis& basis, const BodycamReference::Matrix& matrix)
{
	return FromRows(basis.ToEngine(matrix));
}

BodycamReference::Matrix ReferenceFromEnginePoint(const BodycamReference::EngineBasis& basis, const Fvector& point)
{
	Fmatrix translation;
	translation.identity();
	translation.c = point;
	return ReferenceFromEngine(basis, translation);
}

// The elbow pole after the arm takes up the twist of the gun between two gun
// poses about the shoulder-to-wrist axis. Engine points, Reference gun poses.
Fvector SettleArmPole(const BodycamReference::EngineBasis& basis, const Fvector& shoulder, const Fvector& wrist, const Fvector& pole,
	const BodycamReference::Matrix& baseline_gun, const BodycamReference::Matrix& animated_gun)
{
	auto settled = ReferenceFromEnginePoint(basis, pole);
	const auto point = BodycamReference::ClassicArmSettlePole(Position(ReferenceFromEnginePoint(basis, shoulder)),
		Position(ReferenceFromEnginePoint(basis, wrist)), Position(settled), baseline_gun, animated_gun);
	settled[12] = point[0];
	settled[13] = point[1];
	settled[14] = point[2];
	return EngineFromReference(basis, settled).c;
}

// What one frame's controller solve needs, in primary-model space.
struct ControllerFrame
{
	IKinematics* primary = nullptr;
	IKinematics* support = nullptr; // Left-arm model; null when the left arm is not solved.
	Fmatrix delta; // Controller motion of the gun and both grips.
	Fmatrix arm_follow; // Extra motion of the elbow poles only.
	float movement_weight = 0.f;
	float dt = 0.f;
	bool sway = false;
};

// The targets of one Classic solve, in primary-model space unless noted.
// Without a left arm the left goal and pole repeat the right ones and the
// other left fields are not set.
struct ClassicTargets
{
	Fmatrix combined; // Controller and handling motion, before the Reference layers.
	Fmatrix gun, right_goal, left_goal;
	Fvector right_pole, left_pole;
	// The poles before handling and the Reference layers move them.
	Fvector right_base_pole, left_base_pole;
	// The animated hands this frame. original_left is in support-model space.
	Fmatrix original_right, original_left, original_left_primary;
	Fmatrix left_to_primary, primary_to_left;
};

Classic::Vec3 ToVec3(const Fvector& value)
{
	return { value.x, value.y, value.z };
}

// The Reference library's coordinates: the engine's with X mirrored.
const BodycamReference::EngineBasis& ReferenceBasis()
{
	static const BodycamReference::EngineBasis basis(BodycamReference::Matrix{ -1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 });
	return basis;
}
} // namespace

struct HudArms::State
{
	explicit State(player_hud& owner) : m_hud(owner) {}
	void Reset();
	void OnWeaponChanged(const attachable_hud_item* item);
	void UpdateAndApply(const ArmPose& pose, float dt, const Fmatrix& camera);

	void ReadSimulationPose(const ArmPose& pose);
	void UpdateAuthoredMotionProfile(float dt);
	void UpdateClassicLayers(float dt, CWeapon* weapon, bool allowed);
	void UpdateClassicHandling(float dt, CWeapon* weapon, bool allowed);
	bool FullLoweringInfluence() const;
	Fmatrix ClassicParentFrame() const;
	void SolveControllers(float dt);
	void UpdateArmChain(float dt);
	ArmChainSolve* ChainFor(const Fmatrix& model_to_world, ArmChainSolve& storage) const;
	void SolveArmIkController(const ControllerFrame& frame);
	void SolveClassicController(const ControllerFrame& frame);
	void BuildClassicTargets(const ControllerFrame& frame, ClassicTargets& targets);
	void ApplyReferenceLayers(const ControllerFrame& frame, ClassicTargets& targets);
	BodycamReference::ClassicRigidLimit LimitClassicReach(const ControllerFrame& frame, const ClassicTargets& targets) const;
	void SolveClassicArms(const ControllerFrame& frame, ClassicTargets& targets, const BodycamReference::ClassicRigidLimit& limit);

	player_hud& m_hud;
	HudArmChain m_arms[kArmCount];
	u16 m_primary_anchor = BI_NONE;
	// Shared by every Classic layer.
	u32 m_layers_frame = u32(-1); // Layers update once per frame.
	Fvector m_item_position = { 0.f, 0.f, 0.f };
	Fvector m_item_rotation = { 0.f, 0.f, 0.f };
	Fvector m_fire_direction = { 0.f, 0.f, 1.f };
	bool m_weapon_geometry_valid = false;

	// Arm IK controller, as read from the simulation.
	struct ArmIkController
	{
		Fvector rotation = { 0.f, 0.f, 0.f };
		Fvector arm_follow = { 0.f, 0.f, 0.f };
		float movement_weight = 0.f;
		float movement_response = kDefaultArmIkMovementResponse;
		float tension = 1.f;
		float weight = 0.f;
		bool active = false;
	} m_arm_ik;

	// The arm chain. Camera Decoupling turns the displayed camera away from the HUD
	// camera the models hang on; the shoulders follow the displayed camera as a spring
	// (the body) so the open ends of the arm meshes stay off screen, and the arms
	// reach back to the gun. The elbows and the shrug follow the body and the hands
	// without springs of their own, so walking reaches them unchanged.
	struct ArmChainState
	{
		Fmatrix camera = Fidentity; // The HUD camera of this frame.
		Fmatrix view = Fidentity; // The displayed camera of this frame, when view_valid.
		bool view_valid = false;
		bool active = false;
		BodycamReference::ArmSpring<3> turn_spring; // Rotation vector of the body, HUD-camera space.
		BodycamReference::ArmSpring<3> shift_spring; // Offset of the body, HUD-camera space.
		Fmatrix world = Fidentity; // The body as a world motion.
	} m_chain;

	// Walk motion measured from the weapon's own animation, per motion.
	struct AuthoredMotion
	{
		xr_map<u32, AuthoredMotionProfile> profiles; // By motion id, measured once per equip.
		AuthoredPhaseFollower phase;
		u32 phase_key = u32(-1); // The motion the follower tracks.
		float profile_weight = 0.f;
		AuthoredMotionGains gains;
	} m_authored;

	// Mouse-driven arm settling and movement-linked handling.
	struct Handling
	{
		Classic::HandlingState state;
		BodycamReference::ClassicLookSway sway;
		BodycamReference::ClassicSwayOutput sway_output;
		Fmatrix delta = Fidentity;
		bool delta_active = false;
		void ResetObservation()
		{
			state = {};
			sway.Reset();
		}
		void Reset()
		{
			ResetObservation();
			sway_output = {};
			delta.identity();
			delta_active = false;
		}
	} m_handling;

};

void HudArms::State::Reset()
{
	for (HudArmChain& arm : m_arms)
		arm = HudArmChain();
	m_arm_ik = {};
	m_chain = {};

	IKinematics* right_model = m_hud.m_model->dcast_PKinematics();
	HudArmChain& right = m_arms[kRightArm];
	right.clavicle = ResolveArmBone(right_model, "r_clavicle", "bip01_r_clavicle");
	right.upperarm = ResolveArmBone(right_model, "r_upperarm", "bip01_r_upperarm");
	right.forearm = ResolveArmBone(right_model, "r_forearm", "bip01_r_forearm");
	right.twist = ResolveArmBone(right_model, "r_forearm_twist", "bip01_r_forearm_twist");
	right.hand = ResolveArmBone(right_model, "r_hand", "bip01_r_hand");
	m_primary_anchor = ResolveArmBone(right_model, "lead_gun", "ancor_0");

	IKinematics* left_model = m_hud.m_model_2->dcast_PKinematics();
	HudArmChain& left = m_arms[kLeftArm];
	left.clavicle = ResolveArmBone(left_model, "l_clavicle", "bip01_l_clavicle");
	left.upperarm = ResolveArmBone(left_model, "l_upperarm", "bip01_l_upperarm");
	left.forearm = ResolveArmBone(left_model, "l_forearm", "bip01_l_forearm");
	left.twist = ResolveArmBone(left_model, "l_forearm_twist", "bip01_l_forearm_twist");
	left.hand = ResolveArmBone(left_model, "l_hand", "bip01_l_hand");

	OnWeaponChanged(m_hud.attached_item(0));
}

void HudArms::State::ReadSimulationPose(const ArmPose& pose)
{
	m_arm_ik.active = pose.active;
	m_arm_ik.rotation.set(pose.wrist_rot);
	m_arm_ik.arm_follow.set(pose.arm_follow_rot);
	m_arm_ik.movement_weight = pose.movement_weight;
	m_arm_ik.movement_response = pose.movement_response;
	m_arm_ik.tension = pose.tension;
}

void HudArms::State::UpdateAuthoredMotionProfile(float dt)
{
	const auto fade_profile = [&]
	{
		m_authored.profile_weight = std::max(0.f, m_authored.profile_weight - dt * kProfileFadeOutSpeed);
	};
	// The walk stopped: it coasts on at its rate while it fades out, and the
	// follower starts in phase with the clip next time only once the walk is gone,
	// so resyncing never jumps a visible walk.
	const auto stop_following = [&]
	{
		fade_profile();
		m_authored.phase.phase = WrapCycle(m_authored.phase.phase + m_authored.phase.rate * dt);
		if (m_authored.profile_weight <= 0.f)
			m_authored.phase.valid = false;
	};

	IKinematicsAnimated* const models[kArmCount] = { m_hud.m_model, m_hud.m_model_2 };
	attachable_hud_item* item = m_hud.attached_item(0);
	CWeapon* weapon = item ? smart_cast<CWeapon*>(item->m_parent_hud_item) : nullptr;
	const bool profile_allowed = weapon && weapon->GetState() == CWeapon::eIdle && m_hud.script_anim_part == u8(-1) && m_arm_ik.active &&
		m_arm_ik.movement_weight > kProfileMinimumMovement && PlaysGait(*item);
	float phase = 0.f;
	if (!profile_allowed || !models[kRightArm] || !models[kLeftArm] || m_primary_anchor == BI_NONE ||
		!ReadActiveHandMotion(m_hud.m_model, item, phase))
	{
		stop_following();
		return;
	}
	const u32 motion_key = item->m_active_hand_motion.val;

	const auto found = m_authored.profiles.find(motion_key);
	const AuthoredMotionProfile& profile = found != m_authored.profiles.end() ? found->second :
		m_authored.profiles.emplace(motion_key, MeasureAuthoredMotion(models, m_arms, m_primary_anchor, item->m_active_hand_motion)).first->second;
	if (!profile.valid)
	{
		stop_following();
		return;
	}

	// A visible walk pulls into the new clip's phase gradually instead.
	if (motion_key != m_authored.phase_key && m_authored.profile_weight <= 0.f)
		m_authored.phase.valid = false;
	m_authored.phase_key = motion_key;
	m_authored.phase.Update(phase, dt);

	// Another clip's gains take over gradually while the walk is visible.
	const float gain_blend = m_authored.profile_weight <= 0.f ? 1.f : 1.f - std::exp(-kProfileFadeOutSpeed * dt);
	m_authored.gains.controller += (profile.gains.controller - m_authored.gains.controller) * gain_blend;
	m_authored.gains.wrist += (profile.gains.wrist - m_authored.gains.wrist) * gain_blend;
	m_authored.gains.arm += (profile.gains.arm - m_authored.gains.arm) * gain_blend;
	m_authored.profile_weight += std::clamp(1.f - m_authored.profile_weight, -dt * kProfileFadeOutSpeed, dt * kProfileReadyFadeInSpeed);
}

void HudArms::State::UpdateAndApply(const ArmPose& pose, float dt, const Fmatrix& camera)
{
	m_chain.camera = camera;
	ReadSimulationPose(pose);
	UpdateAuthoredMotionProfile(dt);
	SolveControllers(dt);
}

void HudArms::State::OnWeaponChanged(const attachable_hud_item* item)
{
	m_layers_frame = u32(-1);
	m_handling.Reset();
	m_weapon_geometry_valid = false;
	m_item_position.set(0.f, 0.f, 0.f);
	m_item_rotation.set(0.f, 0.f, 0.f);
	m_fire_direction.set(0.f, 0.f, 1.f);
	m_authored = {};
	ClearAuthoredPoles(m_arms);

	if (!item)
		return;

	m_item_position.set(item->m_measures.m_item_attach[0]);
	m_item_rotation.set(item->m_measures.m_item_attach[1]);
	m_fire_direction.set(item->m_measures.m_fire_direction);
	m_weapon_geometry_valid = true;
}

bool HudArms::State::FullLoweringInfluence() const
{
	// Script animations own the hands until they have blended out.
	return m_hud.script_anim_part == u8(-1) && m_hud.script_anim_offset_factor <= EPS_S;
}

// The first-person camera frame in the primary HUD model's space. Reference
// motion is relative to the camera; this keeps the rotation of the HUD
// attachment out of it.
Fmatrix HudArms::State::ClassicParentFrame() const
{
	Fmatrix eye = EyeFrame(*Actor()->cam_FirstEye());
	eye.i.normalize_safe();
	eye.j.crossproduct(eye.k, eye.i);
	eye.j.normalize_safe();
	Fmatrix inverse, result;
	inverse.invert(m_hud.m_transform);
	result.mul_43(inverse, eye);
	return result;
}

void HudArms::State::UpdateClassicLayers(float dt, CWeapon* weapon, bool allowed)
{
	if (m_layers_frame == Device.dwFrame)
		return;
	m_layers_frame = Device.dwFrame;
	m_handling.delta.identity();
	m_handling.delta_active = false;
	m_handling.sway_output = {};
	UpdateClassicHandling(dt, weapon, allowed);
}

void HudArms::State::UpdateClassicHandling(float dt, CWeapon* weapon, bool allowed)
{
	const auto& settings = GetConfig().handling;
	// Weapon actions keep the handling offset while it settles out. A script or
	// item animation owns the hands outright, so there is no grip to carry.
	const bool script_owns_hands = m_hud.script_anim_part != u8(-1);
	if (!weapon || script_owns_hands || (!settings.directional_weapon_inertia && !settings.movement_linked_handling))
	{
		m_handling.ResetObservation();
		return;
	}
	if (!m_arms[kRightArm].Solvable() || m_primary_anchor == BI_NONE)
		return;

	auto* physics = Actor()->character_physics_support()->movement();
	Fvector velocity;
	physics->GetCharacterVelocity(velocity);
	Classic::HandlingInput input;
	input.dt = dt;
	input.enabled = settings.movement_linked_handling;
	input.world_velocity = ToVec3(velocity);
	Fvector x = m_hud.m_transform.i;
	Fvector y = m_hud.m_transform.j;
	Fvector z = m_hud.m_transform.k;
	x.normalize_safe();
	y.normalize_safe();
	z.normalize_safe();
	input.right = ToVec3(x);
	input.up = ToVec3(y);
	input.forward = ToVec3(z);

	// The mouse-driven elbow settling runs only while the Classic layers have the hands.
	BodycamReference::ClassicSwayInput look;
	look.enabled = allowed && settings.directional_weapon_inertia && m_weapon_geometry_valid;
	if (look.enabled)
	{
		const auto pose = BodycamReference::Decompose(ReferenceBasis().CameraWorldToReference(ToRows(EyeFrame(*Actor()->cam_FirstEye()))));
		look.control = BodycamReference::CameraPovFromWorld(pose.position, pose.rotation, kControlFov).rotation;
	}
	look.dt = dt;
	look.aiming = weapon->IsZoomed();
	look.magnified = weapon->GetZoomType() == 0;
	look.lookWeight = allowed ? 1. : 0.;
	m_handling.sway_output = m_handling.sway.Update(look);

	input.grounded = physics->Environment() != CPHMovementControl::peInAir;
	input.ads_weight = weapon->GetZRotatingFactor();
	input.suppressed = !allowed;
	input.contact_serial = Actor()->BodycamStepSerial();
	const auto output = Classic::Update(m_handling.state, input);
	m_handling.delta.c.set(float(output.x), float(output.y), float(output.z));
	m_handling.delta_active = m_handling.delta.c.square_magnitude() > kMinimumHandlingOffsetSq;
}

// Updates every controller for the frame and solves the arms once: the
// arm IK controller alone, or combined with the Classic layers.
void HudArms::State::SolveControllers(float dt)
{
	IKinematics* primary = m_hud.m_model ? m_hud.m_model->dcast_PKinematics() : nullptr;
	IKinematics* support = m_hud.m_model_2 ? m_hud.m_model_2->dcast_PKinematics() : nullptr;
	attachable_hud_item* item = m_hud.attached_item(0);
	CWeapon* weapon = item ? smart_cast<CWeapon*>(item->m_parent_hud_item) : nullptr;
	const bool layer_allowed = AllowsControllerLayer(weapon, m_hud.script_anim_part);
	UpdateClassicLayers(dt, weapon, layer_allowed && FullLoweringInfluence());
	const float target_weight = m_arm_ik.active && layer_allowed ? 1.f : 0.f;
	const float blend_speed = target_weight > m_arm_ik.weight ? kControllerEnterSpeed : kControllerExitSpeed;
	m_arm_ik.weight += std::clamp(target_weight - m_arm_ik.weight, -blend_speed * dt, blend_speed * dt);

	UpdateArmChain(dt);

	ControllerFrame frame;
	frame.sway = m_handling.sway_output.ownsLook;
	const bool classic_layers = m_handling.delta_active || frame.sway;
	if (!primary || (m_arm_ik.weight < kIdleWeight && !classic_layers && !m_chain.active))
	{
		ClearAuthoredPoles(m_arms);
		return;
	}

	Fvector mouse_wrist_rot = m_arm_ik.rotation;
	Fvector arm_follow_rot = m_arm_ik.arm_follow;
	Fvector authored_walk_rot = { 0.f, 0.f, 0.f };
	Fvector authored_walk_pos = { 0.f, 0.f, 0.f };
	const float authored_weight = m_arm_ik.movement_weight * m_authored.profile_weight;
	if (authored_weight > kIdleWeight)
	{
		const AuthoredWalkMotion authored = CalculateAuthoredWalkMotion(m_authored.phase.phase, authored_weight, m_authored.gains);
		authored_walk_rot.set(authored.rotation.x, authored.rotation.y, authored.rotation.z);
		authored_walk_pos.set(authored.translation.x, authored.translation.y, authored.translation.z);

		// The arms absorb part of the walking swing rejected by barrel stabilization.
		const float arm_follow = CalculateAuthoredArmFollow(m_authored.gains.arm);
		Fvector authored_arm_rot = authored_walk_rot;
		authored_arm_rot.mul(arm_follow);
		arm_follow_rot.add(authored_arm_rot);
	}
	mouse_wrist_rot.mul(m_arm_ik.weight);
	authored_walk_rot.mul(m_arm_ik.weight);
	authored_walk_pos.mul(m_arm_ik.weight);
	arm_follow_rot.mul(m_arm_ik.weight);

	if (!m_arms[kRightArm].Solvable() || m_primary_anchor == BI_NONE || (!m_hud.m_adjust_mode && !m_weapon_geometry_valid))
	{
		ClearAuthoredPoles(m_arms);
		return;
	}

	Fmatrix mouse_rotation;
	mouse_rotation.setHPB(mouse_wrist_rot.x, mouse_wrist_rot.y, mouse_wrist_rot.z);
	Fmatrix walk_rotation;
	walk_rotation.setHPB(authored_walk_rot.x, authored_walk_rot.y, authored_walk_rot.z);
	const Fvector& item_position = m_hud.m_adjust_mode ? m_hud.m_adjust_obj[0] : m_item_position;
	const Fvector& item_rotation = m_hud.m_adjust_mode ? m_hud.m_adjust_obj[1] : m_item_rotation;
	const Fvector authored_fire_axis = CalculateFireAxis(primary, m_primary_anchor, item_position, item_rotation, m_fire_direction);
	const Fmatrix stabilized_walk_rotation = ExtractTwistRotation(walk_rotation, authored_fire_axis);
	Fmatrix rotation;
	rotation.mul_43(mouse_rotation, stabilized_walk_rotation);
	Fmatrix arm_follow_rotation;
	arm_follow_rotation.setHPB(arm_follow_rot.x, arm_follow_rot.y, arm_follow_rot.z);
	const Fvector controller_pivot = BonePosition(primary, m_primary_anchor);

	frame.primary = primary;
	frame.support = support && m_arms[kLeftArm].Solvable() ? support : nullptr;
	frame.delta = RotationAboutPivot(controller_pivot, rotation);
	frame.delta.c.add(authored_walk_pos);
	frame.arm_follow = RotationAboutPivot(controller_pivot, arm_follow_rotation);
	frame.movement_weight = m_arm_ik.movement_weight * m_arm_ik.weight;
	frame.dt = dt;
	if (classic_layers)
		SolveClassicController(frame);
	else
		SolveArmIkController(frame);
}

// The body: the shoulders follow body_follow of the turn and offset from the HUD camera to
// Camera Decoupling's displayed camera, as springs.
void HudArms::State::UpdateArmChain(float dt)
{
	const auto& settings = GetConfig().sim.arm_ik;
	m_chain.active = settings.enable && settings.chain;
	m_chain.world.identity();
	if (!m_chain.active)
	{
		m_chain.view_valid = false;
		m_chain.turn_spring = {};
		m_chain.shift_spring = {};
		return;
	}
	CActor* actor = Actor();
	m_chain.view_valid = actor && actor->cam_BodycamComposedView(m_chain.view);
	Fmatrix inverse_camera, local = Fidentity;
	inverse_camera.invert(m_chain.camera);
	if (m_chain.view_valid)
		local.mul_43(inverse_camera, m_chain.view);
	Fquaternion rotation;
	rotation.set(local);
	Fvector axis;
	float angle = 0.f;
	rotation.get_axis_angle(axis, angle);
	if (angle > PI)
		angle -= PI_MUL_2;
	angle *= settings.body_follow;
	const float follow = settings.body_follow;
	const BodycamReference::ArmSpring<3>::Value turn_target{ axis.x * angle, axis.y * angle, axis.z * angle };
	const BodycamReference::ArmSpring<3>::Value shift_target{ local.c.x * follow, local.c.y * follow, local.c.z * follow };
	const BodycamReference::ArmSpringTuning tuning =
		BodycamReference::ArmSpringFromFeel(settings.shoulder_settle_time, settings.shoulder_bounce, m_arm_ik.tension, kChainShoulderResponse);
	const auto& turn = m_chain.turn_spring.Update(turn_target, tuning, dt, kChainMaxTurnSpeed);
	const auto& shift = m_chain.shift_spring.Update(shift_target, tuning, dt);

	Fvector turned = { float(turn[0]), float(turn[1]), float(turn[2]) };
	const float turn_angle = turned.magnitude();
	Fquaternion body;
	if (turn_angle > EPS_S)
		body.rotation(turned.div(turn_angle), turn_angle);
	else
		body.identity();
	Fmatrix body_local;
	body_local.mk_xform(body, Fvector().set(float(shift[0]), float(shift[1]), float(shift[2])));
	m_chain.world.mul_43(m_chain.camera, body_local);
	m_chain.world.mulB_43(inverse_camera);
}

// The arm chain as one arm's solve needs it; null while the chain is off.
ArmChainSolve* HudArms::State::ChainFor(const Fmatrix& model_to_world, ArmChainSolve& storage) const
{
	if (!m_chain.active)
		return nullptr;
	const auto& settings = GetConfig().sim.arm_ik;
	Fmatrix world_to_model;
	world_to_model.invert(model_to_world);
	storage.body.mul_43(world_to_model, m_chain.world);
	storage.body.mulB_43(model_to_world);
	storage.shrug_max = deg2rad(settings.shrug_max);
	storage.softness = settings.reach_softness * .01f;
	return &storage;
}

// One combined controller for the arm IK motion and every Classic layer;
// each arm is solved once.
void HudArms::State::SolveClassicController(const ControllerFrame& frame)
{
	ClassicTargets targets;
	BuildClassicTargets(frame, targets);
	if (frame.sway)
		ApplyReferenceLayers(frame, targets);
	const BodycamReference::ClassicRigidLimit limit = LimitClassicReach(frame, targets);
	SolveClassicArms(frame, targets, limit);
}

// The gun, both hands and both elbow poles after the controller and the handling offset.
void HudArms::State::BuildClassicTargets(const ControllerFrame& frame, ClassicTargets& targets)
{
	IKinematics* primary = frame.primary;
	HudArmChain& right = m_arms[kRightArm];
	targets.combined = frame.delta;
	if (m_handling.delta_active)
		targets.combined.mul_43(m_handling.delta, frame.delta);
	targets.original_right = primary->LL_GetBoneInstance(right.hand).mTransform;
	targets.gun.mul_43(targets.combined, primary->LL_GetBoneInstance(m_primary_anchor).mTransform);
	targets.right_goal.mul_43(targets.combined, targets.original_right);
	targets.right_pole =
		FilterAuthoredArmPole(right, BonePosition(primary, right.forearm), frame.movement_weight, m_arm_ik.movement_response, frame.dt);
	frame.arm_follow.transform_tiny(targets.right_pole);
	targets.right_base_pole = targets.right_pole;
	if (m_handling.delta_active)
		m_handling.delta.transform_tiny(targets.right_pole);
	targets.left_goal = targets.right_goal;
	targets.left_pole = targets.right_pole;
	targets.left_base_pole = targets.right_base_pole;
	if (!frame.support)
		return;

	HudArmChain& left = m_arms[kLeftArm];
	Fmatrix inverse_primary;
	inverse_primary.invert(m_hud.m_transform);
	targets.left_to_primary.mul_43(inverse_primary, m_hud.m_transform_2);
	targets.primary_to_left.invert(targets.left_to_primary);
	targets.original_left = frame.support->LL_GetBoneInstance(left.hand).mTransform;
	targets.original_left_primary.mul_43(targets.left_to_primary, targets.original_left);
	targets.left_goal.mul_43(targets.combined, targets.original_left_primary);
	targets.left_pole = FilterAuthoredArmPole(
		left, BonePosition(frame.support, left.forearm), frame.movement_weight, m_arm_ik.movement_response, frame.dt);
	targets.left_to_primary.transform_tiny(targets.left_pole);
	frame.arm_follow.transform_tiny(targets.left_pole);
	targets.left_base_pole = targets.left_pole;
	if (m_handling.delta_active)
		m_handling.delta.transform_tiny(targets.left_pole);
}

// Look settling: mouse sway turns the elbows only, the gun and the wrists keep their pose.
void HudArms::State::ApplyReferenceLayers(const ControllerFrame& frame, ClassicTargets& targets)
{
	const BodycamReference::EngineBasis& basis = ReferenceBasis();
	const auto parent = ReferenceFromEngine(basis, ClassicParentFrame());
	const auto settled_gun = ReferenceFromEngine(basis, targets.gun);
	const auto swayed_gun = BodycamReference::ApplyClassicLookSway(settled_gun, parent, m_handling.sway_output);
	targets.right_pole = SettleArmPole(
		basis, BonePosition(frame.primary, m_arms[kRightArm].upperarm), targets.right_goal.c, targets.right_pole, settled_gun, swayed_gun);
	if (frame.support)
	{
		Fvector shoulder = BonePosition(frame.support, m_arms[kLeftArm].upperarm);
		targets.left_to_primary.transform_tiny(shoulder);
		targets.left_pole = SettleArmPole(basis, shoulder, targets.left_goal.c, targets.left_pole, settled_gun, swayed_gun);
	}
}

// Handling moves the gun and both wrists as one rigid body under one reach limit, so the gun never goes where the fixed-shoulder
// arm solver would clamp a wrist. Look settling alone moves no wrist.
BodycamReference::ClassicRigidLimit HudArms::State::LimitClassicReach(const ControllerFrame& frame, const ClassicTargets& targets) const
{
	if (!m_handling.delta_active)
		return { ToPortable(targets.combined), 1. };

	IKinematics* primary = frame.primary;
	const HudArmChain& right = m_arms[kRightArm];
	const BodycamReference::ClassicArmReach right_reach{ ToVector(BonePosition(primary, right.upperarm)),
		ToVector(BonePosition(primary, right.forearm)), ToVector(targets.original_right.c) };
	BodycamReference::ClassicArmReach left_reach;
	if (frame.support)
	{
		const HudArmChain& left = m_arms[kLeftArm];
		Fvector shoulder = BonePosition(frame.support, left.upperarm);
		Fvector elbow = BonePosition(frame.support, left.forearm);
		targets.left_to_primary.transform_tiny(shoulder);
		targets.left_to_primary.transform_tiny(elbow);
		left_reach = { ToVector(shoulder), ToVector(elbow), ToVector(targets.original_left_primary.c) };
	}
	return BodycamReference::LimitClassicRigidController(ToPortable(primary->LL_GetBoneInstance(m_primary_anchor).mTransform),
		ToPortable(targets.gun), right_reach, frame.support ? &left_reach : nullptr, ToPortable(frame.delta));
}

// Regenerates every target from the one limited controller, so the gun and
// both wrists keep their grip, and solves the arms.
void HudArms::State::SolveClassicArms(
	const ControllerFrame& frame, ClassicTargets& targets, const BodycamReference::ClassicRigidLimit& limit)
{
	IKinematics* primary = frame.primary;
	const Fmatrix controller = ToEngine(limit.delta);
	targets.gun.mul_43(controller, primary->LL_GetBoneInstance(m_primary_anchor).mTransform);
	targets.right_goal.mul_43(controller, targets.original_right);
	if (frame.support)
		targets.left_goal.mul_43(controller, targets.original_left_primary);
	if (limit.alpha < 1)
	{
		targets.right_pole.lerp(targets.right_base_pole, targets.right_pole, float(limit.alpha));
		if (frame.support)
			targets.left_pole.lerp(targets.left_base_pole, targets.left_pole, float(limit.alpha));
	}

	ArmChainSolve right_chain, left_chain;
	SolveArmToHand(primary, m_arms[kRightArm], targets.right_goal.c, targets.right_pole, controller,
		ChainFor(m_hud.m_transform, right_chain));
	// The right hand may have carried the anchor along; it ends on the gun target either way.
	Fmatrix inverse_anchor, anchor_delta;
	inverse_anchor.invert(primary->LL_GetBoneInstance(m_primary_anchor).mTransform);
	anchor_delta.mul_43(targets.gun, inverse_anchor);
	TransformBone(primary, m_primary_anchor, anchor_delta);
	if (!frame.support)
		return;

	Fmatrix support_goal, inverse_original, support_delta;
	support_goal.mul_43(targets.primary_to_left, targets.left_goal);
	Fvector support_pole = targets.left_pole;
	targets.primary_to_left.transform_tiny(support_pole);
	inverse_original.invert(targets.original_left);
	support_delta.mul_43(support_goal, inverse_original);
	SolveArmToHand(
		frame.support, m_arms[kLeftArm], support_goal.c, support_pole, support_delta, ChainFor(m_hud.m_transform_2, left_chain));
}

// The weapon and both authored grips form one rigid controller: each hand
// moves to the target the controller gives it and the arm is solved behind it.
void HudArms::State::SolveArmIkController(const ControllerFrame& frame)
{
	HudArmChain& right = m_arms[kRightArm];
	const bool anchor_follows_right_hand = IsHandDescendant(frame.primary, m_primary_anchor, right.hand);
	Fvector right_target = BonePosition(frame.primary, right.hand);
	frame.delta.transform_tiny(right_target);
	Fvector right_pole = FilterAuthoredArmPole(
		right, BonePosition(frame.primary, right.forearm), frame.movement_weight, m_arm_ik.movement_response, frame.dt);
	frame.arm_follow.transform_tiny(right_pole);
	ArmChainSolve right_chain, left_chain;
	SolveArmToHand(frame.primary, right, right_target, right_pole, frame.delta, ChainFor(m_hud.m_transform, right_chain));
	if (!anchor_follows_right_hand)
		TransformBone(frame.primary, m_primary_anchor, frame.delta);
	if (!frame.support)
		return;

	HudArmChain& left = m_arms[kLeftArm];
	const Fmatrix support_delta = ConvertModelDelta(m_hud.m_transform, m_hud.m_transform_2, frame.delta);
	const Fmatrix support_arm_follow = ConvertModelDelta(m_hud.m_transform, m_hud.m_transform_2, frame.arm_follow);
	Fvector left_target = BonePosition(frame.support, left.hand);
	support_delta.transform_tiny(left_target);
	Fvector left_pole = FilterAuthoredArmPole(
		left, BonePosition(frame.support, left.forearm), frame.movement_weight, m_arm_ik.movement_response, frame.dt);
	support_arm_follow.transform_tiny(left_pole);
	SolveArmToHand(frame.support, left, left_target, left_pole, support_delta, ChainFor(m_hud.m_transform_2, left_chain));
}

HudArms::HudArms(player_hud* hud) : m_state(std::make_unique<State>(*hud)) {}

HudArms::~HudArms() = default;

void HudArms::Reset()
{
	m_state->Reset();
}

void HudArms::UpdateAndApply(const ArmPose& pose, float dt, const Fmatrix& camera)
{
	m_state->UpdateAndApply(pose, dt, camera);
}

void HudArms::OnWeaponChanged(const attachable_hud_item* item)
{
	m_state->OnWeaponChanged(item);
}

} // namespace Bodycam
