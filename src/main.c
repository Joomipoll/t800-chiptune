#include "synth.h"
#include "stdint.h"

// Static allocation of channels, descriptors, and Workspace within 4 KB of internal SRAM
#pragma IMS_on(internal_ram)
static Channel	cmd_ch[NUM_VOICES];
static Channel	req_ch[NUM_VOICES];
static Channel	out_ch[NUM_VOICES];
static Channel	halt_ch;

static Process	p_router;
static Process	p_mixer;
static Process	p_voices[NUM_VOICES];

static uint32_t ws_router[WS_ROUTER_BYTES / 4];
static uint32_t ws_voices[NUM_VOICES][WS_VOICE_BYTES / 4];
static uint32_t ws_mixer[WS_MIXER_BYTES / 4];
#pragma IMS_off(internal_ram)

int main(void) {
	Channel *cmd_ptrs[NUM_VOICES];
	Channel *req_ptrs[NUM_VOICES];
	Channel *out_ptrs[NUM_VOICES];
	int i;

	ChanInit(&halt_ch);
	for (i = 0; i < NUM_VOICES; i++) {
		ChanInit(&cmd_ch[i]);
		ChanInit(&req_ch[i]);
		ChanInit(&out_ch[i]);
		cmd_ptrs[i] = &cmd_ch[i];
		req_ptrs[i] = &req_ch[i];
		out_ptrs[i] = &out_ch[i];
	}

	// Static initialization of processes without heap memory allocation
	ProcInit(&p_router, router_proc, ws_router, WS_ROUTER_BYTES, 2, LINK0_IN_ADDR, cmd_ptrs);
	ProcInit(&p_mixer,	mixer_proc,  ws_mixer,	WS_MIXER_BYTES,  2, req_ptrs, out_ptrs);

	for (i = 0; i < NUM_VOICES; i++) {
		ProcInit(&p_voices[i], voice_proc, ws_voices[i], WS_VOICE_BYTES, 3,
				 &cmd_ch[i], &req_ch[i], &out_ch[i]);
	}

	// The DSP loop runs at High priority, while external link parsing runs at Low
	ProcRunHigh(&p_mixer);
	for (i = 0; i < NUM_VOICES; ProcRunHigh(&p_voices[i++]));
	ProcRunLow(&p_router);

	(void)ChanInChar(&halt_ch);
	return 0;
}
