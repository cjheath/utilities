CC	=	gcc
HDRS	=	mandel.h adam7.h log2.h
SRCS	=	adam7.c main.c mandel.c hslmap.c hslrgb.c log2.c
#	HSBmap.c XCrDynCmap.c XCrHsbCmap.c
OBJS	=	$(SRCS:.c=.o)

COPT	=	-Wall -O3
CFLAGS	=	-I. $(COPT) -DHZ=100 # -DDEFCMAP 
LIBS	=	-L/usr/X11/lib -lX11 -lm

mandel:	$(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LIBS)

$(OBJS): $(HDRS)
