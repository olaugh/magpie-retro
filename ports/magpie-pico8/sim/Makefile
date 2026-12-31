SRC=$(wildcard lua/*.c)
OBJ=$(SRC:.c=.o)
FL=-O3 -flto -mcpu=native -w -DLUA_COMPAT_ALL -x c++ -std=c++17 -I. -Ilua
p8sim: p8sim.cpp $(OBJ)
	c++ -O3 -flto -mcpu=native -w -std=c++17 -I. -Ilua -include fix32.h -o $@ p8sim.cpp $(OBJ)
lua/%.o: lua/%.c fix32.h
	c++ $(FL) -c -o $@ $<
