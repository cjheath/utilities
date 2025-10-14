ALL	=	btree licence util vbl
AR	=	/usr/usg/usg/bin/Ar
OTHERS	=	Makefile tmac.an.new tabpx80.c 

all purge clean:
	for i in $(ALL); do cd $$i; make $@; cd ..; done

print:
	@for i in $(ALL); do cd $$i; make $@; cd ..; done

ar:
	@rm -f ../doc.A
	$(AR) cq ../doc.A $(OTHERS)
	for i in $(ALL); do cd $$i; make ar AR=$(AR); cd ..;\
		$(AR) q ../doc.A $$i.A; rm $$i.A ; done

unar:
	$(AR) x ../doc.A
	-mkdir $(ALL)
	for i in $(ALL); do cd $$i; $(AR) x ../$$i.A Makefile;\
		make unar AR=$(AR); cd ..; rm $$i.A; done
