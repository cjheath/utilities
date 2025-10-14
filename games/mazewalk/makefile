# Makefile for mazewalk

CCXX		=	g++
CXXFLAGS	=	-Wall -g -I$(OUIBASE)/include
LIBS		=	-L$(OUIBASE)/lib  \
			-louic -lapi -lnpis -ldoo -lice -lage \
			-lopc -lmsg -ltyp -ldim \
			-lmeq -lodh -losa -ltool \
			-lhsh -ltrc -ldbg -lmis -lptg -lutl \
			-lxo -lxpt \
			-L/usr/local/swim/lib -L/usr/X11/lib \
			-lXm -lXpm -lXext -lXt -lX11 \
			-lm -ldl

all:	mazewalk

maze.o:	maze.cxx
	$(CCXX) -c maze.cxx

mazewalk:	mazewalk.o maze.o
	$(CCXX) $(CXXFLAGS) -o $@ mazewalk.o maze.o $(LIBS)

mazewalk.o:	mazewalk.cxx maze.hxx mazewalk.h
	$(CCXX) $(CXXFLAGS) -c mazewalk.cxx

mazewalk.h:	mazewalk.opp
	ouimkdct mazewalk.oui 120
	cpp -P mazewalk.opp > mazewalk.opl
	OUIDICTPATH=.:%X ouicomp -d mazewalk.oui  -C -i mazewalk.opl
	OUIDICTPATH=.:%X ouihdrgn -n mazewalk
	rm -f mazewalk.opl

clean:
	rm -f mazewalk *.o mazewalk.h mazewalk.opl mazewalk.oui
