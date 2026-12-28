SRC=$(filter-out lua/lua.c lua/luac.c,$(wildcard lua/*.c))
CF=-O2 -DLUA_USE_POSIX -w
all: picosim picocount
picosim: picosim.c weights.h $(SRC)
	cc $(CF) -o $@ picosim.c $(SRC) -lm
picocount: picosim.c weights.h $(SRC)
	cc $(CF) -DPICO_COUNT -o $@ picosim.c $(SRC) -lm
