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

CFLAGS	=	-I../h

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

HEADER	=	vbl.h
SOURCE	=	vladdrec.c vlalloc.c vlatab.c vlclose.c vlcreat.c vltrunc.c\
		vlfree.c vllget.c vllock.c vlopen.c vlread.c vluse.c vlwrite.c
OBJECT	=	vlclose.o vlcreat.o vltrunc.o vlread.o vluse.o vladdrec.o\
		vlwrite.o vlfree.o vlalloc.o vlatab.o vllock.o vllget.o vlopen.o

all:	vbl.a

$(HEADER) $(SOURCE):	RCS/$$@,v
	co -q $@

vbl.a:	$(OBJECT)
	$(RM) vbl.a
	$(AR) cq vbl.a $(OBJECT)
	$(RANLIB) vbl.a

lint:
	$(LINT) $(CFLAGS) ../util/util.ln $(SOURCE)

ar:
	cd Test; $(MAKE) $(MFLAGS) ar
	$(RM) ../vbl.A
	$(Ar) cq ../vbl.A Makefile vbl.ln $(HEADER) $(SOURCE) Test.A
	$(RM) Test.A

unar:
	-mkdir Test
	$(Ar) x ../vbl.A
	cd Test; $(Ar) x ../Test.A Makefile
	cd Test; $(MAKE) $(MFLAGS) unar
	$(RM) Test.A

print:
	@pr $(PRFLAGS) Makefile $(HEADER) $(SOURCE)
	@cd Test; $(MAKE) $(MFLAGS) print

clean:
	$(RM) errs mlog *.o

purge:	clean
	$(RM) vbl.a

$(OBJECT):	$(HEADER)
