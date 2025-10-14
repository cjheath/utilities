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
	LDFLAGS="$(LDFLAGS)" \
	PR="$(PR)" \
	RANLIB="$(RANLIB)" \
	RM="$(RM)" \
	SHELL=$(SHELL) \
	STRIP="$(STRIP)"

HEADER	=	bt.h dberrs.h sets.h tp.h unibase.h var.h vbl.h

all:	$(HEADER)

$(HEADER):	RCS/$$@,v
	co -q $@

lint:

print:
	@$(CPR) $(HEADER)

ar:
	$(RM) ../h.A
	$(Ar) cq ../h.A Makefile $(HEADER)

unar:
	$(Ar) x ../h.A
