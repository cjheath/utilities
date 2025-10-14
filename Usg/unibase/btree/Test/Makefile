H	=	../../h

Ar	=	/u/redgum/cjh/bin/Ar
AR	=	ar
CC	=	cc
CFLAGS	=	-g -I$H
CHOWN	=	chall cjh redgum
CPR	=	cpr
DESTDIR	=	.
IMV	=	cp -x			# copy or move for install
LIBC	=	-lc
LINT	=	lint -pu
LDFLAGS	=	-n
PR	=	pr
RANLIB	=	ranlib
RM	=	rm -f
SHELL	=	/bin/sh
STRIP	=	strip

MFLAGS=	\
	Ar=$(Ar) \
	AR="$(AR)" \
	AS=$(AS) \
	CC=$(CC) \
	CFLAGS="$(CFLAGS)" \
	CHOWN="$(CHOWN)" \
	CPR="$(CPR)" \
	DESTDIR=$(DESTDIR) \
	IMV="$(IMV)" \
	LIBC="$(LIBC)" \
	LINT="$(LINT)" \
	LDFLAGS="$(LDFLAGS)" \
	PR="$(PR)" \
	RANLIB="$(RANLIB)" \
	RM="$(RM)" \
	SHELL=$(SHELL) \
	STRIP="$(STRIP)"

ALL	=	creat add dump # delb list rlist
HEADER	=	btest.h
SOURCE	=	creat.c add.c delb.c dump.c list.c rlist.c util.c
OBJECTS	=	creat.o add.o delb.o dump.o list.o rlist.o util.o
LIB	=	../btree.a ../../util/util.a

all:	$(ALL)

$(ALL):	btest.h util.o $(LIB)

add:	add.o 
	$(CC) -o add add.o util.o $(LIB)
creat:	creat.o 
	$(CC) -o creat creat.o util.o $(LIB)
delb:	delb.o 
	$(CC) -o delb delb.o util.o $(LIB)
dump:	dump.o 
	$(CC) -o dump dump.o $(LIB)
list:	list.o 
	$(CC) -o list list.o util.o $(LIB)
rlist:	rlist.o 
	$(CC) -o rlist rlist.o util.o $(LIB)

ar:
	$(RM) ../Test.A
	$(Ar) cq ../Test.A Makefile $(HEADER) $(SOURCE) result*

unar:
	$(Ar) x ../Test.A $(SOURCE)

print:
	@$(CPR) $(HEADER) $(SOURCE)

purge clean:
	$(RM) $(ALL) $(OBJECTS)
