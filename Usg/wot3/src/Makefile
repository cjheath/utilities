#
#	Makefile for wot, a personal filing system
#

U	=	../../unibase

W	=	/u/redgum/cjh/wim
LFLAGS	=	/today/src/nls/libnls.a $W/scr/scr.o $W/wim/libwim.a $W/base/libbase.a -lcurses
COPT	=	-I/today/src/h

#T	=	/today/src
#LFLAGS	=	$T/display/libdisplay.a
#COPT	=	 -I$T/h

CFLAGS	=	$(COPT) -I$U/h
LINT	=	lint -pu $(CFLAGS)
LLIBS	=	$U/*/*.ln
PRFLAGS	=	

HEADER	=	wot.h
SOURCE	=	file.c find.c print.c video.c wot.c key.c util.c trace.o
OBJECTS	=	$(SOURCE:.c=.o)

LIBES	=	$U/unibase.a

wot:	$(OBJECTS) load.o $(LIBES)
	$(CC) $(CFLAGS) -o wot $(OBJECTS) load.o $G $(LIBES) $(LFLAGS)

lint:
	$(LINT) $(LLIBS) $(SOURCE)

$(OBJECTS):	$(HEADER)

screen_u.o:	screen.c
	$(CC) -c -DUSA screen.c

print:	$(HEADER) $(SOURCE) $(SUPPC)
	pr $(PRFLAGS) Makefile $(HEADER) $(SOURCE)

clean:
	rm -fr $(OBJECTS) screen*.o
