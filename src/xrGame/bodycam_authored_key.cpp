#include "../xrEngine/stdafx.h"
#include "bodycam_authored_key.h"
#include "../Include/xrRender/Kinematics.h"
#include "../Include/xrRender/KinematicsAnimated.h"
#include "../Layers/xrRender/Animation.h"
#include "../Layers/xrRender/AnimationKeyCalculate.h"
#include "../xrEngine/bone.h"

Fmatrix BodycamAuthoredBoneTransform(IKinematicsAnimated* model, const MotionID& motion, const CBlend& moment, u16 bone)
{
	IKinematics* const K = model->dcast_PKinematics();
	Fmatrix result = Fidentity;
	for (u16 id = bone; id != BI_NONE; id = K->LL_GetData(id).GetParentID())
	{
		CKey key;
		Dequantize(key, moment, *model->LL_GetMotion(motion, id));
		Fmatrix local;
		local.mk_xform(key.Q, key.T);
		result.mulA_43(local);
	}
	return result;
}
