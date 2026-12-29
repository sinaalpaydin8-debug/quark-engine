// Stride queries and locomotion-phase synchronisation on the native step
// manager: the footstep clock bodycam presentation follows.
#include "stdafx.h"
#include "step_manager.h"
#include "bodycam_reference/gait_phase.h"
#include "../Include/xrRender/KinematicsAnimated.h"

bool CStepManager::has_stride() const
{
	return !m_step_info.disable && m_blend && !m_blend->stop_at_end && m_legs_count == 2 && m_step_info.params.cycles &&
		m_blend->timeTotal > 0;
}

float CStepManager::stride_time() const
{
	if (!has_stride() || m_blend->speed <= 0)
		return 0.f;
	// Same arithmetic update() uses to schedule each step sound.
	return m_blend->timeTotal / m_blend->speed / m_step_info.params.cycles;
}

bool CStepManager::foot_phase(float& phase) const
{
	using namespace BodycamReference;
	const float cycle = stride_time();
	const auto& params = m_step_info.params;
	const float left = params.step[0].time;
	const float right = params.step[1].time;
	if (cycle <= 0.f || left == right)
		return false;
	const float elapsed = float(s32(Device.dwTimeGlobal - m_time_anim_started)) / 1000.f;
	phase = FootPhase(WrapFootPhase(elapsed / cycle), left, right);
	return true;
}
