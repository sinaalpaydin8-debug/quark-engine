#pragma once

#include <memory>

struct attachable_hud_item;
class player_hud;

namespace Bodycam
{
struct ArmPose;

// The arm controllers on the HUD rig: the arm IK controller, the arm chain and
// the handling layer solve both arms once per frame. Ported to QUARK-ENGINE
// without the regrip and recoil clips.
class HudArms
{
public:
	explicit HudArms(player_hud* hud);
	~HudArms();

	// Resolves the arm bones of the loaded HUD models.
	void Reset();
	// camera is the HUD camera the models were placed from this frame.
	void UpdateAndApply(const ArmPose& pose, float dt, const Fmatrix& camera);
	void OnWeaponChanged(const attachable_hud_item* item);
private:
	struct State;

	std::unique_ptr<State> m_state;
};
} // namespace Bodycam
