.PHONY: all clean

CC=gcc
CFLAGS=-Wall
MTHREAD=../lib/libmthread.a -I..
EXEC=mutex semaphore condition key

all: $(EXEC)

../lib/libmthread.a:
	(cd .. ; make)

%: %.c ../lib/libmthread.a ../mthread.h
	$(CC) $(CFLAGS) $< $(MTHREAD) -o $@

clean:
	rm -vf $(EXEC)
