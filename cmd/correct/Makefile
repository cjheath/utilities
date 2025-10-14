#
#	Spelling correcter Makefile.
#
#	$Header: Makefile,v 1.6 88/01/20 12:27:27 cjh Exp $
HOME	=	/u/redgum/cjh

LIBDIR	=	.
#LIBDIR	=	/usr/local/lib

SPELL_FILE =	$(LIBDIR)/correct.hash
DSPELL_FILE =	-DSPELL_FILE='"$(SPELL_FILE)"'
DLOG_FILE =	-DLOG_FILE='"$(LIBDIR)/correct.log"'
DLOG_MAIL =	-DLOG_MAIL='"mailx -s Spelling hpausli!cjh"' $(DLOG_MAIL2)
DLOG_MAIL2 =	-DLOG_MAIL2='"/bin/mail hpausli!cjh"'

#	If you change DNHASH, rebuild the hash table....
#DNHASH =	-DHASHBITS=1048573L -DNHASH=17?	# For a 131K hash file
#DNHASH	=	-DHASHBITS=2097143L -DNHASH=31	# For a 256K hash file
DNHASH	=	-DHASHBITS=3145721L -DNHASH=46	# For a 393K hash file
#DNHASH	=	-DHASHBITS=4194301L -DNHASH=??	# For a 512K hash file
#DNHASH	=	-DHASHBITS=8388593L -DNHASH=??	# For a 1 Meg hash file

CFLAGS	=	-g $(DNHASH) $(DSPELL_FILE) # $(DLOG_FILE) $(DLOG_MAIL)
SHELL	=	/bin/sh

SRC	=	generate.c add.c correct.c tweak.c good.c
ALL	=	$(SRC:.c=) spell

all:	$(ALL)

spell:	correct
	ln correct spell

man:	correct.man
correct.man:	correct.1
	nroff -man correct.1 >$@

hash:	$(SPELL_FILE)
$(SPELL_FILE): add generate hash.c dictc.Z
	> $(SPELL_FILE)
	zcat dictc.Z | generate | add

shar: correct.shar
correct.shar: Makefile $(SRC) hash.c correct.1
	shar correct.1 Makefile $(SRC) hash.c >$@

clean:
	rm -f $(ALL) *.o bad errs correct.shar

#	Find words that may result from errors (tweak) in words in our
#	dictionary that are passed by the hash table but aren't in the
#	dictionary.
#
#	I.e. find the most common 'false passes'
#
#	This takes about 3 hours on an HP9000/840, mainly in 'good',
#	which has to check about 22 million words!

dictc.sort:	dictc.Z
	zcat dictc.Z |generate | sort -u >dictc.sort

bad:	generate $(SPELL_FILE) dictc.sort tweak good
	zcat dictc.Z |generate |tweak |good |sort -u |comm -13 dictc.sort - >bad
