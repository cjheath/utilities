AR	=	/u/guests/rfg/bin/Ar
U		= ../../unibase
W		= ../src

HEADER		= $W/wot.h design.h
SOURCE		= design.c readscr.c screen.c wrtscr.c
OBJECTS		= design.o readscr.o screen.o wrtscr.o
LIBES		= $U/unibase.a
LFLAGS		= -lcurses # -ltermcap

CFLAGS		= -I$W -I$U/h -O
LINTFLAGS	= -pachbu
LINTLIBRARIES	= $U/*/*.ln
PRFLAGS		= 

design:	design.o wrtscr.o $(HEADER)
	$(CC) -o design design.o wrtscr.o $W/video.o $G $(LIBES) $(LFLAGS)

screen:	screen.o wrtscr.o $(HEADER)
	$(CC) -o screen screen.o wrtscr.o $G $(LIBES) $(LFLAGS)

.o:	$(HEADER)

clean:
	rm -f $(OBJECTS) design screen

lint:
	lint $(LINTFLAGS) -I$W -I$U/h $(LINTLIBRARIES) $(SOURCE)

ar:
	@rm -f ../screen.A
	$(AR) cq ../screen.A Makefile $(SOURCE) design.h

unar:
	$(AR) x ../screen.A

print:
	-pr $(HEADER) $(SOURCE) | lpr
