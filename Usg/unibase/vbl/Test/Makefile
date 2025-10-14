H	=	../../h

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

H	=	../../h
CFLAGS	=	-I$h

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

EXE	=	test stest
OBJECTS	=	test.o stest.o
DATA	=	testfile.*

result:	test
	(time test) 2>&1 >result

test:	test.o
	$(CC) -o test test.o ../vbl.a ../../util/util.a

stest:	stest.o
	$(CC) -o stest stest.o ../vbl.a ../../util/util.a

stest.o:
	$(CC) $(CFLAGS) -DSLOW -c test.c
	mv test.o stest.o

ar:
	$(RM) ../Test.A
	$(Ar) cq ../Test.A Makefile test.c result*

unar:
	$(Ar) x ../Test.A

print:
	@$(PR) Makefile
	@$(CPR) test.c result*

clean:
	$(RM) errs mlog $(OBJECTS) $(EXE) $(DATA)

purge:	clean
	$(RM) result*
