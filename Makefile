all: inc/wavetables.h

inc/wavetables.h: host/gen_waves.lua
	lua host/gen_waves.lua > inc/wavetables.h

clean:
	rm -f inc/wavetables.h

