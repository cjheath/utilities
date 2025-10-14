#-------------------------------------------------------------
# Chogm - recursive descent chown/chgrp/chmod
# Makefile
#-------------------------------------------------------------
# $Header: Makefile,v 2.0 87/01/08 13:12:19 brian Rel $

#CFLAGS	=	-O
SHELL	=	/bin/sh

IDIR	=	/usr/local/bin
INAME	=	$(IDIR)/chogm
MNAME	=	/usr/local/man/man1/chogm.1
CHALL	=	/usr/local/bin/chall
FILES	=	README Makefile chogm.1 chogm.c

all:	chogm

chogm: chogm.c
	$(CC) $(CFLAGS) -o $@ chogm.c

chogm.out: chogm.1
	nroff -man chogm.1 >$@

s500: ALWAYS
	$(MAKE) CFLAGS="$(CFLAGS) -Wl,-M8192" all

install: $(INAME) $(MNAME)

# Install chogm, preserving the last chogm.
$(INAME): chogm
	-if [ -s $(INAME) ] ;\
	then \
		cp $(INAME) $(INAME).old ;\
	fi
	cp chogm $(INAME)

$(MNAME): chogm.1
	cp chogm.1 $@

# Create a link to chogm called chall.  This doesn't work 100% right on
# systems with no chall, but it's good enough for now.
CHALLBAK=	/usr/contrib/bin/CHALL
link: $(CHALL)
$(CHALL): $(INAME) $(CHALLBAK)
	-ln -f $(INAME) $(IDIR)/chall

# Back up the existing contrib chall command.
$(CHALLBAK):
	-[ -f /usr/contrib/bin/chall -a ! -f $(CHALLBAK) ] && \
		mv /usr/contrib/bin/chall $(CHALLBAK)

clobber clean:
	-rm -f chogm *.o ERRS core .oERRS chogm.shar chogm.out

shar: chogm.shar
chogm.shar: $(FILES)
	shar -Cvcs $(FILES) >$@

ALWAYS:
