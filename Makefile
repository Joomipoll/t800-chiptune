CC	= icc
LINK	= ilink
CONF	= iconf
CFLAGS	= -t8 -O2 -Iinc -Wall
OBJS	= src/main.tco src/voice.tco src/router.tco src/mixer.tco

all: synth.btl

inc/wavetables.h: host/gen_waves.lua
	lua host/gen_waves.lua > inc/wavetables.h

%.tco: %.c inc/synth.h inc/wavetables.h
	$(CC) $(CFLAGS) $< -o $@

synth.lku: $(OBJS)
	$(LINK) $(OBJS) -l cstart.lnk -l clibs.lnk -o synth.lku

synth.btl: synth.lku synth.cfs
	$(CONF) synth.cfs -o synth.btl

clean:
	rm -f src/*.tco synth.lku synth.btl inc/wavetables.h

