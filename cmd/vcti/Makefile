#
#	vcti - Terminal based CTI multi-windowing system
#
MACHINE	=	300

CSRC	=	vcti.cxx job.cxx getpty.cxx holdsigs.cxx
cSRC	=	printf.c
HDRS	=	getpty.hxx holdsigs.hxx job.hxx

OBJS	=	$(CSRC:.cxx=.o) $(cSRC:.c=.o)
LIBDIR	=	/src/forms/release/$(MACHINE)/lib
LIBS	=	-L $(LIBDIR) -lcti -lwim -lcur -lcxx

I	=	-I/src/forms/release/include
CCFLAGS	=	$I -g # -O

all:	vcti

vcti:	$(OBJS)
	$(CCXX) $(CCFLAGS) -o $@ $(OBJS) $(LIBS)

CCXX	=	CC
.SUFFIXES:      .cxx
.cxx.o:
	$(CCXX) $(CCFLAGS) -c $<
