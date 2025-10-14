AR	=	/user/usg/usg/bin/Ar
U	=	../../unibase
W	=	../src
HP	=	/src/today/src/hp

HEADER	=	$W/wot.h
SOURCE	=	build.c
OBJECTS	=	build.o
WOBJ	=	$W/file.o $W/load.o $W/key.o

CFLAGS	=	-g -I$W -I$U/h -I$(HP)/h
LIBES	=	$U/unibase.a
LINTFLAGS=	-pachbu
LINTLIB	=	$U/*/*.ln
PRFLAGS	=

build:	build.o $(LIBES) $(WOBJ)
	$(CC) -o build build.o $(WOBJ) $(LIBES)

lint:
	lint $(LINTFLAGS) $(LINTLIB) $(SOURCE)

.o:	$(HEADER)

print:	$(HEADER) $(SOURCE) $(SUPPC)
	pr $(PRFLAGS) Makefile $(HEADER) $(SOURCE) $(SUPPC)

clean:
	rm -fr $(OBJECTS)

ar:
	@rm -f ../util.A
	$(AR) cq ../util.A Makefile $(SOURCE)

unar:
	$(AR) x ../util.A
