H	=	../h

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

HEADER	=	bt.h
SOURCE	=	btadd.c btcreat.c btdb.c btdel.c btnext.c btprev.c \
		btfind.c btthis.c btio.c
OBJECTS	=	btadd.o btcreat.o btdb.o btdel.o btnext.o btprev.o \
		btfind.o btthis.o btio.o

PRFLAGS	= 

all:	btree.a

$(HEADER) $(SOURCE):	RCS/$$@,v
	co -q $@

btree.a: $(OBJECTS)
	$(AR) r btree.a $(OBJECTS)
	$(RANLIB) btree.a

$(OBJECTS):	$(HEADER)

lint:
	$(LINT) $(CFLAGS) ../util/util.ln $(SOURCE)

ar:
	cd Test ; $(MAKE) $(MFLAGS) ar
	$(RM) ../btree.A
	$(Ar) cq ../btree.A Makefile btree.ln $(HEADER) $(SOURCE) Test.A
	$(RM) Test.A

unar:
	$(Ar) x ../btree.A
	-mkdir Test
	cd Test; $(Ar) x ../Test.A Makefile; $(MAKE) $(MFLAGS) unar

print:
	$(PR) Makefile
	$(CPR) $(HEADER) $(SOURCE)
	@cd Test; $(MAKE) print $(MFLAGS)

clean:
	$(RM) Test.A $(OBJECTS)
	cd Test; $(MAKE) $(MFLAGS) clean

purge:	clean
	$(RM) btree.a
