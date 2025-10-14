H	=	../h

Ar	=	/u/redgum/cjh/bin/Ar
AR	=	ar
CC	=	cc
CFLAGS	=	-O -I\$$H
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

HEADERS	=	video.h
SOURCE	=	video.c
OBJECT	=	video.o
LIB	=	video.a

all:	$(LIB)

$(HEADERS) $(SOURCE):	RCS/$$@,v
	co -q $@

$(LIB):	$(OBJECT)
	$(AR) cr $(LIB) $(OBJECT)

lint:

print:
	@$(CPR) $(HEADERS) $(SOURCE)
ar:
	$(RM) ../video.A
	$(Ar) cq ../video.A Makefile $(HEADERS) $(SOURCE)

unar:
	$(Ar) x ../video.A

video.c: video.h
