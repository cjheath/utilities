#
#	grep and regex routines (PUBLIC DOMAIN)
#
#	by:
#	Ozan S. Yigit (oz)
#	Dept. of Computer Science
#	York University
#
#	grep main program by:
#	Clifford Heath, Hewlett Packard Australian Software Operation.
#	(UUCP: hplabs!hpfcla!hpausla!cjh, ACSnet: cjh@hpausla.oz)
# 
MAXDFA	=	10240	# Maximum size of compiled pattern

CFLAGS	=	-O -DMAXDFA="$(MAXDFA)"

SRC	=	regex.c re_fail.c
OBJ	=	$(SRC:.c=.o)
LIB	=	regex.a

all:	lib xgrep

lib:	$(LIB)

$(LIB):	$(OBJ)
	ar r $@ $?

xgrep:  xgrep.o $(LIB)
	cc -o xgrep xgrep.o $(LIB) -lcurses

shar: xgrep.shar
xgrep.shar: ReadMe Makefile regex.3 xgrep.1 xgrep.c $(SRC)
	shar ReadMe Makefile regex.3 xgrep.1 xgrep.c $(SRC) >xgrep.shar

dist:	xgrep.shar send
send:	.bluegum .redgum .hpauslf .hpauslh
	sendfile `echo $?| sed s/\\./cjh:/g` xgrep.shar
	touch $?

debug:
	cc -O -DDEBUG -o xgrep xgrep.c regex.c re_fail.c
lint:
	lint -phc regex.c re_fail.c
clean:
	rm -f *.o errs regex.shar
purge:	clean
	rm -f xgrep $(LIB)
