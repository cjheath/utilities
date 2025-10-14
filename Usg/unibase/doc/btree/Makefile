AR	=	/usr/usg/usg/bin/Ar

SOURCE	=	BT_INTRO bt_* 
TERM	=	px80

all:	doc

doc:	$(SOURCE)
	nroff -man.new -T$(TERM) $(SOURCE) > doc

print:	doc
	@cat doc

ar:
	@rm -f ../btree.A
	$(AR) cq ../btree.A Makefile $(SOURCE)

unar:
	$(AR) x ../btree.A

clean purge:
	rm -f doc
