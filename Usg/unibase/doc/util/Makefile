AR	=	/usr/usg/usg/bin/Ar

SOURCE	=	DB_INTRO
TERM	=	px80

all:	doc

doc:	$(SOURCE)
	nroff -man.new -T$(TERM) $(SOURCE) > doc

print:	doc
	@cat doc

ar:
	@rm -f ../util.A
	$(AR) cq ../util.A Makefile $(SOURCE)

unar:
	$(AR) x ../util.A

clean purge:
	rm -f doc
