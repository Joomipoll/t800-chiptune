#include <stddef.h>
#include <process.h>
#include "synth.h"
#include "wavetables.h"
#include "stdint.h"

typedef struct {
	uint16_t step;
	uint16_t vol;
	uint16_t env_rate;
	uint16_t phase;
	uint8_t  wave_idx;
	uint8_t  level;
	uint8_t  env_state; // 0=off, 1=attack, 2=sustain, 3=release
	uint8_t  env_cnt;
} VoiceState;

// Tables for 3 commands only, using bitmasks: VOL, RATE, STEP
static const uint8_t CMD_OFF[] = {
	offsetof(VoiceState, vol),
	offsetof(VoiceState, env_rate),
	offsetof(VoiceState, step)
};
static const uint16_t CMD_MASK[] = { 0x001FU, 0x00FFU, 0xFFFFU };

void voice_proc(Process *p, Channel *cmd_in, Channel *req_in, Channel *sample_out) {
	VoiceState st = { 0, 31, 16, 0, 0, 0, 0, 0 };
	VoiceCmd cmd;
	uint8_t idx, k;
	int32_t raw, sample;

	(void)p;
	while (1) {
		// Phase accumulator and 7-bit index 
		st.phase += st.step;
		idx = (uint8_t)((st.phase >> 6) & 0x7FU);
		raw = (int32_t)WAVETABLES[st.wave_idx][idx];

		// ADSR state machine
		if (st.env_state != 0 && ++st.env_cnt >= st.env_rate) {
			st.env_cnt = 0;
			if (st.env_state == 1) {
				if (++st.level >= 15) {
					st.level = 15;
					st.env_state = 2;
				}
			} else if (st.env_state == 3) {
				if (st.level > 0) {
					st.level--;
				} else {
					st.env_state = 0;
				}
			}
		}

		// Int amplitude scaling
		sample = (raw * (int32_t)(st.level + 1) * (int32_t)(st.vol + 1)) >> 9;

		// Waiting for a command OR a sample request from the mixer
		while (1) {
			if (ProcAlt(cmd_in, req_in, NULL) == 0) {
				ChanIn(cmd_in, &cmd, sizeof(VoiceCmd));
				if (cmd.op == CMD_NOTE_ON) {
					st.env_state = 1;
					st.level = 0;
					st.env_cnt = 0;
				} else if (cmd.op == CMD_NOTE_OFF) {
					if (st.env_state != 0) st.env_state = 3;
				} else if (cmd.op == CMD_SET_WAVE) {
					if (cmd.arg < NUM_WAVES) st.wave_idx = (uint8_t)cmd.arg;
				} else if (cmd.op >= CMD_SET_VOL && cmd.op <= CMD_SET_STEP) {
					k = (uint8_t)(cmd.op - CMD_SET_VOL);
					*(uint16_t *)((uint8_t *)&st + CMD_OFF[k]) = cmd.arg & CMD_MASK[k];
				}
			} else {
				(void)ChanInChar(req_in);
				ChanOutInt(sample_out, sample);
				break;
			}
		}
	}
}
