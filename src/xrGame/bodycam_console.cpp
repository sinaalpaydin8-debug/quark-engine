#include "stdafx.h"
#include "bodycam_camera.h"
#include "bodycam_settings.h"
#include "../xrEngine/xr_ioconsole.h"
#include "../xrEngine/xr_ioc_cmd.h"

#include <algorithm>
#include <cmath>

// Bodycam console commands (port of asuparabekon/xray-monolith-bodycam, Classic mode).
namespace Bodycam
{
class CCC_BodycamPreset : public IConsole_Command
{
public:
	explicit CCC_BodycamPreset(LPCSTR N) : IConsole_Command(N) { bEmptyArgsHandled = TRUE; }
	void Execute(LPCSTR args) override { ApplyPreset(args && xr_strlen(args) ? atoi(args) : kDefaultPreset); }
	void Info(TInfo& I) override { xr_sprintf(I, "0=off, 1=balanced, 2=default"); }
};

class CCC_BodycamDump : public IConsole_Command
{
public:
	explicit CCC_BodycamDump(LPCSTR N) : IConsole_Command(N) { bEmptyArgsHandled = TRUE; }
	void Execute(LPCSTR) override { DumpConfigBindings(); }
	void Info(TInfo& I) override { xr_sprintf(I, "prints the bodycam settings"); }
};

// A 0/1 console command over a bool setting.
class CCC_BodycamBool : public CCC_Integer
{
public:
	explicit CCC_BodycamBool(BoolBinding* binding) : CCC_Integer(binding->console_name, &binding->console_value, 0, 1), m_target(binding->value) {}
	void Execute(LPCSTR args) override
	{
		CCC_Integer::Execute(args);
		*m_target = *value != 0;
	}

private:
	bool* m_target;
};

class CCC_BodycamFloat : public CCC_Float
{
public:
	CCC_BodycamFloat(const FloatBinding& binding) : CCC_Float(binding.console_name, binding.value, binding.min_value, binding.max_value) {}
	void Execute(LPCSTR args) override
	{
		const float v = float(atof(args));
		if (!std::isfinite(v) || v < min - EPS || v > max + EPS)
			InvalidSyntax();
		else
			*value = std::clamp(v, min, max);
	}
};

void RegisterConsoleCommands()
{
	CMD1(CCC_BodycamPreset, "bodycam_preset");
	CMD1(CCC_BodycamDump, "bodycam_dump");

	u32 count = 0;
	const FloatBinding* float_bindings = GetFloatBindings(count);
	for (u32 i = 0; i < count; ++i)
		Console->AddCommand(xr_new<CCC_BodycamFloat>(float_bindings[i]));

	BoolBinding* bool_bindings = GetBoolBindings(count);
	for (u32 i = 0; i < count; ++i)
		Console->AddCommand(xr_new<CCC_BodycamBool>(&bool_bindings[i]));
}
} // namespace Bodycam
