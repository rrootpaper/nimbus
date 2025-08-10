all:
	gcc src/*.c -o player -lncurses -lpthread -ldl -lm