AR	=	/usr/usg/usg/bin/Ar

HEADER	=	tp.h tp.1.h
SOURCE	=	tpclean.c tpclose.c tpdelete.c tpfget.c tpfopen.c tpfput.c\
		tpget.c tpkill.c tpkutil.c tplock.c tpmake.c tpnew.c tpopen.c\
		tpput.c tpstart.c tpundo.c

OBJECT	=	tpclean.o tpclose.o tpdelete.o tpfget.o tpfopen.o tpfput.o\
		tpget.o tpkill.o tpkutil.o tplock.o tpmake.o tpnew.o tpopen.o\
		tpput.o tpstart.o tpundo.o

CFLAGS	=	-I../h
LINTFLAGS =	-pachbu
LINTLIB	=	../util/util.ln ../btree/btree.ln ../vbl/vbl.ln

all:	tp.a

tp.a:	$(OBJECT)
	ar rc tp.a $(OBJECT)
	ranlib tp.a

order:	$(OBJECT)
	lorder $(OBJECT)|tsort>order

lint:
	lint $(LINTFLAGS) $(CFLAGS) $(LINTLIB) $(SOURCE)

ar:
	cd Test; make ar AR=$(AR)
	@rm -f ../tp.A
	$(AR) cq ../tp.A Makefile llib-tp $(HEADER) $(SOURCE) Test.A
	rm -f Test.A

unar:
	$(AR) x ../tp.A
	-mkdir Test
	cd Test; $(AR) x ../Test.A Makefile
	cd Test; make unar AR=$(AR)
	@rm -f Test.A

print:
	@pr $(PRFLAGS) $(HEADER) $(SOURCE)
	@cd Test; make print

clean:
	rm -f $(OBJECT) mlog

purge:	clean
	rm -f tp.a
