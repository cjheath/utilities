#
#	vw - Job control faked with pty's.
#

CFLAGS	=	-g # -O

all:	vw

vw:	vw.o printf.o
	$(CC) $(CFLAGS) -o $@ vw.o printf.o

WIM	=	/src/wim
LIBD	=	$(WIM)/lib/debug300
LIBS	=	$(LIBD)/libwim.a $(LIBD)/libcurses.a

vwim:	vwim.c printf.o $(LIBS)
	$(CC) -I$(WIM)/h $(CFLAGS) -o $@ vwim.c printf.o $(LIBS)
