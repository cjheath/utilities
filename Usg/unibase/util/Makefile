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

H	=	../h
CFLAGS	=	-I$H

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

HEADER	=	$H/unibase.h $H/sets.h $H/var.h $H/dberrs.h
SOURCE	=	db.c mkfname.c getmask.c exception.c lock.c copy.c cmp.c \
		sets.c dberrs.c
OBJECT	=	db.o mkfname.o getmask.o exception.o lock.o copy.o cmp.o

all:	util.a

$(SOURCE):	RCS/$$@,v
	co -q $@

util.a:	$(OBJECT)
	$(RM) util.a
	$(AR) cq util.a $(OBJECT)
	$(RANLIB) util.a

lint:
	$(LINT) $(CFLAGS) $(SOURCE)

ar:
	$(RM) ../util.A
	$(Ar) cq ../util.A Makefile util.ln $(SOURCE)

unar:
	$(Ar) x ../util.A

print:
	@$(PR) Makefile $(HEADER) $(SOURCE)

clean:
	$(RM) $(OBJECTS)

purge:	clean
	$(RM) util.a

sets.o:		$H/sets.h

$H/unibase.h:	$H/dberrs.h
exception.c:	dberrs.c
