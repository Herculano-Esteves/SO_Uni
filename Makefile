CC = gcc
CFLAGS = -Wall -g -Iinclude $(shell pkg-config --cflags glib-2.0)
LDFLAGS = $(shell pkg-config --libs glib-2.0)

all: folders dserver dclient

dserver: bin/dserver

dclient: bin/dclient

folders:
	@mkdir -p src include obj bin tmp

bin/dserver: obj/dserver.o obj/utils.o obj/execute.o obj/read.o obj/file.o obj/cache.o
	$(CC) $^ -o $@ $(LDFLAGS)

bin/dclient: obj/dclient.o obj/utils.o
	$(CC) $^ -o $@ $(LDFLAGS)

obj/%.o: src/%.c
	$(CC) -c $< -o $@ $(CFLAGS)

clean:
	rm -f obj/* tmp/* bin/*

format:
	clang-format -i src/*.c include/*.h
