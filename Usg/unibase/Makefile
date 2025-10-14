H	=	h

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
RANLIB	=	: ranlib
RM	=	rm -f
SHELL	=	/bin/sh
STRIP	=	strip
GETMAKEFILE=	if [ \! -s Makefile ]; then co -q Makefile; fi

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

LIB	=	btree util vbl
ALL	=	h $(LIB) video
OTHERS	=	Makefile

All:	all

all print clean purge:
	for i in $(ALL);\
	do	cd $$i;\
		echo $$i:;\
		$(GETMAKEFILE);\
		$(MAKE) $(MFLAGS) $@;\
		cd ..;\
	done

lib:
	for i in $(LIB);\
	do	cd $$i;\
		echo $$i:\
		$(GETMAKEFILE);\
		$(MAKE) $(MFLAGS) all;\
		cd ..;\
	done

install:
	$(RM) unibase.a
	-mkdir tmp
	for i in $(LIB);\
	do	cd tmp; \
		$(AR) x ../$$i/$$i.a; \
		cd ..;\
	done
	cd tmp; \
	$(AR) cq ../unibase.a *.o
	$(RM) tmp/*
	-rmdir tmp
	$(RANLIB) unibase.a

ar:
	$(RM) unibase.A
	$(Ar) cq unibase.A $(OTHERS)
	for i in $(ALL); \
	do	cd $$i; \
		$(GETMAKEFILE);\
		$(MAKE) ar $(MFLAGS);\
		cd ..; \
		$(Ar) q unibase.A $$i.A; \
		$(RM) $$i.A; \
	done

unar:
	-mkdir $(ALL)
	$(Ar) x unibase.A
	for i in $(ALL); \
	do cd $$i; \
		$(Ar) x ../$$i.A Makefile;\
		$(MAKE) $(MFLAGS) unar; \
		cd ..; \
		$(RM) $$i.A; \
	done
