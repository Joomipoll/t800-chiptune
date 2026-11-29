#include "synth.h"

#pragma IMS_on(internal_ram)
static uint32_t ws_voice[WS_VOICE_BYTES / 4];
#pragma IMS_off(internal_ram)

int main() {
	Process *p_voice = ProcAlloc(voice_proc, ws_voice, WS_VOICE_BYTES, 0);
	ProcRun(p_voice);

	return 0;
}
