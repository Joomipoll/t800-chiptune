#include "synth.h"
#include "stdint.h"

void router_proc(Process *p, Channel *link0_in, Channel *cmd_out[NUM_VOICES]) {
	uint8_t hdr, b1, b2, ch;
	VoiceCmd cmd;

	(void)p;
	while (1) {
		hdr = (uint8_t)ChanInChar(link0_in);
		ch = hdr & 0x03U;
		cmd.op = (hdr >> 4) & 0x0FU;
		cmd.arg = 0;

		if (cmd.op >= CMD_SET_WAVE && cmd.op <= CMD_SET_RATE) {
			cmd.arg = (uint8_t)ChanInChar(link0_in);
		} else if (cmd.op == CMD_SET_STEP) {
			b1 = (uint8_t)ChanInChar(link0_in);
			b2 = (uint8_t)ChanInChar(link0_in);
			cmd.arg = (uint16_t)b1 | ((uint16_t)b2 << 8);
		}

		if (cmd.op >= CMD_NOTE_ON && cmd.op <= CMD_SET_STEP) ChanOut(cmd_out[ch], &cmd, sizeof(VoiceCmd));
	}
}

