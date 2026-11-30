# Download mongoose.c and mongoose.h from https://github.com/cesanta/mongoose into this folder first.
# Linux/macOS: make     |  Windows (MinGW): gcc server.c mongoose.c -o server.exe -lws2_32
all:
	gcc -o server server.c mongoose.c -W -Wall
run: all
	./server
