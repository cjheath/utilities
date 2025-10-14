#
# Makefile for tprof/tmon, a realtime profiler for Linux
# Author: Clifford Heath.
# (c) Copyright 1996 Open Software Associates.  ALL RIGHTS RESERVED
#

CC	=	gcc
CFLAGS	=	-b i486-linux -m486 -malign-loops=2 -malign-jumps=2 \
		-malign-functions=2 -O6 -I/usr/include -Wall \
		-Wstrict-prototypes -Wmissing-prototypes -funsigned-char

all:	libtmon.a tprof test1

libtmon.a:	profil.o tmon.o mretasm.o pmalloc.o
	ar rv $@ $?

tprof:	tprof.c
	$(CC) $(CFLAGS) -o $@ $<

test1:	test1.c libtmon.a
	$(CC) -pg -c $<
	$(CC) -pg -o $@ $@.o libtmon.a

gettimeofday: gettimeofday.c
	$(CC) -o $@ $<

clean:
	rm -f *.o libtmon.a test1 tprof tmon.out
