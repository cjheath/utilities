#
#	Makefile for Australian postcode indexing system.
#
#	Author: Clifford Heath, 1983.
#	These programs are hereby released into the public domain.
#
#	The raw data file "postcode.r" was converted from a tape off a
#	DG machine at Australia Post using dd etc and has been run through
#	"cconv", which is here anyway.  It contains about 14000 entries.
#
#	Read the header file pc.h, and pcsetname.c, then compile.
#	Run build, then nameindex, then enjoy using 'postcode'.
#	If you want a man page, write it yourself.
#

OBJ	=	pcadd.o pcaddrec.o pcget.o pclink.o pclist.o pcnext.o
SRC	=	pcadd.c pcaddrec.c pcget.c pclink.c pclist.c pcnext.c

all:	cconv build postcode nameindex

# Build; the program to compress the data file and build the postcodes index.
build:	build.o $(OBJ) pcsetname.o
	$(CC) -o build build.o $(OBJ) pcsetname.o

# nameindex; build the name index file.
nameindex: nameindex.c pcsetname.o
	$(CC) -o nameindex nameindex.c pcsetname.o

# The postcode lookup program.
postcode:	postcode.o $(OBJ) pcsetname.o
	$(CC) -o postcode postcode.o $(OBJ) pcsetname.o

install: all
	-uncompress postcode.r
	./build
	./nameindex
	compress postcode.r

purge:	clean
	rm -f postcode

clean:
	rm -f *.o
	rm -f build nameindex cconv
