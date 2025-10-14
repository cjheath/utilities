AR	=	/usr/usg/usg/bin/Ar

all:	out

out:	licence
	@ ask
	nroff -ms -Tpx80 licence <input >out

print:	out
	@cat $(PRFLAGS) out

ar:
	@rm -f ../licence.A
	$(AR) cq ../licence.A Makefile ask licence input

unar:
	$(AR) x ../licence.A

clean purge:
	rm -f out
