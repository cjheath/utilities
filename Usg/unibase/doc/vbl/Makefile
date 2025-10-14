AR	=	/usr/usg/usg/bin/Ar

SOURCE	=	VL_INTRO vl_*
TERM	=	px80

all:	doc

doc:	$(SOURCE)
	nroff -man.new -T$(TERM) $(SOURCE) > doc

print:	doc
	@cat doc

ar:
	@rm -f ../vbl.A
	$(AR) cq ../vbl.A Makefile $(SOURCE)

unar:
	$(AR) x ../vbl.A

clean purge:
	rm -f doc
