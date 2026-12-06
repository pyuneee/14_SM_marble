CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic
all: SMMarble.exe
SMMarble.exe: main.c smm_object.c smm_database.c smm_common.h smm_object.h smm_database.h
	$(CC) $(CFLAGS) main.c smm_object.c smm_database.c -o $@
