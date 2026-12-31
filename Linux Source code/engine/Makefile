# Build: make   (needs the SDL2 development package, or: make SDL_INC=path/to/SDL2/include LDFLAGS=-Ldir_with_libSDL2.so)
CXX ?= g++
CC ?= gcc
SDL_CFLAGS := $(shell sdl2-config --cflags 2>/dev/null)
SDL_LIBS   := $(shell sdl2-config --libs 2>/dev/null)
ifneq ($(SDL_INC),)
SDL_CFLAGS := -I$(SDL_INC)
SDL_LIBS   := $(LDFLAGS) -lSDL2
endif
CXXFLAGS += -O2 -std=c++17 -Wall $(SDL_CFLAGS)
SRC := main.cpp pg_data.cpp pg_music_player.cpp enemies.cpp ../src/pg_ai.cpp ../src/pg_ai2.cpp
all: pg_port
opl3.o: opl3.c opl3.h
	$(CC) -O2 -c opl3.c -o $@
stb_vorbis.o: stb_vorbis.c
	$(CC) -O2 -c stb_vorbis.c -o $@
pg_port: $(SRC) opl3.o stb_vorbis.o enemies.h pg_data.h ../src/pg_types.h ../src/pg_waves.h
	$(CXX) $(CXXFLAGS) $(SRC) opl3.o stb_vorbis.o -o $@ $(SDL_LIBS) -lpthread
clean:
	rm -f pg_port opl3.o stb_vorbis.o
