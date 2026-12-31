#ifndef SoundRender_TargetAH
#define SoundRender_TargetAH
#pragma once

#include "soundrender_Target.h"
#include "soundrender_CoreA.h"

class CSoundRender_TargetA : public CSoundRender_Target
{
	typedef CSoundRender_Target inherited;

public:
	// OpenAL
	ALuint pSource;
	ALuint pBuffers[sdef_target_count];
	float cache_gain;
	float cache_pitch;
	float cache_reference_distance = 0.f;
	float cache_max_distance = 0.f;
	Fvector cache_position = { 0.f, 0.f, 0.f };
	Fvector cache_velocity = { 0.f, 0.f, 0.f };
	BOOL cache_relative = FALSE;
	float cache_rolloff = 0.f;
	BOOL cache_parameters_valid = FALSE;
	BOOL cache_bus_valid = FALSE;
	ALint cache_spatialize = -1;
	ALint cache_direct_channels = -1;
	ALuint cache_aux_slot = u32(-1);
	u32 startup_buffers_queued = 0;
	ALuint m_queued_format = 0;
	ALuint m_queued_sample_rate = 0;
	ALuint Slot;
	ALuint m_directFilter = 0;
	BOOL m_directFilterBound = FALSE;
	float cache_filter_gainhf = 1.f;

	ALuint buf_block;
private:
	void invalidate_parameter_cache()
	{
		cache_parameters_valid = FALSE;
		cache_bus_valid = FALSE;
		cache_spatialize = -1;
		cache_direct_channels = -1;
		cache_aux_slot = u32(-1);
		cache_filter_gainhf = -1.f;
	}
	void update_bus_routing();
	void prepare_block_storage();
	void queue_initial_buffer();
	bool fill_block(ALuint BufferID, ALuint block_size);
public:
	CSoundRender_TargetA();
	virtual ~CSoundRender_TargetA();

	void SetSlot(ALuint NewSlot);
	virtual BOOL _initialize();
	virtual void _destroy();
	virtual void _restart();

	virtual void start(CSoundRender_Emitter* E);
	virtual void render();
	virtual void rewind();
	virtual void stop();
	virtual void update();
	virtual void fill_parameters();
	void source_changed();
};
#endif
