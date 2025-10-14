/*
 *	Wot - personal telephone index/database.
 *
 *	This program (c) Copyright 1983 by Users Support Group, Melbourne.
 *	No part of this work may be copied, stored or transmitted in any
 *	form, except with explicit written permission from the copyright
 *	holders.
 */
#include	"wot.h"

struct option {
	int	y,x;
	char	*os;
	char	activ8;
	char	*help;
}
	option[] = {
	22,1,	"Find",         'f',
		"Type the data you wish to search for followed by RETURN",
	22,13,	"+ Next",       '+',
		0,
	22,25,	"Add",          'a',
		"Press HOME key to record the new data",
	22,37,	"Change",       'c',
		"Press HOME key to record the changes",
	22,49,	"Print",        'p',
		0,
	23,1,	"Select",       's',
		"Enter data for the fields you wish to match",
	23,13,	"- Previous",   '-',
		0,
	23,25,	"Duplicate",    'd',
		"Press HOME key to record the new data",
	23,37,	"Remove",       'r',
		0,
	23,49,	"Quit",         'q',
		0,
	-1,0,	0,		0,
		0
};
#define OFIND	(option+0)
#define NEXT	(option+1)
#define ADD	(option+2)
#define CHANGE	(option+3)
#define OPRINT	(option+4)
#define OSELECT (option+5)
#define PREV	(option+6)
#define DUPLIC8 (option+7)
#define REMOVE	(option+8)
#define QUIT	(option+9)

char	*arg;
char	startcom = 'f';
char	*dbname;

main(argc,argv)
char	**argv;
{
#ifdef	unix
	int	interrupt();

	signal(SIGINT,interrupt);
#endif
	if (argc > 1 && argv[1][0] == '-' && argv[1][1] == 'D')
		settrace(*++argv), argc--;
	if (argc > 1)
		arg = argv[1];
	else
		arg = 0;
	scr_init();
	b = datav = 0;
	when {
	noexception:
		init();
		command();
		exit(0);
	others:
		finish();
		raise(AGAIN);	/* Give the message, after cleaning up */
	} endwhen;
}

command()
{
	register struct option *cur;	/* Current option */
	register c;		/* Command */
	register ss;		/* Initial search status */

	scr_attr(A_HALF);
	for (cur = option; cur->y >= 0; cur++)
		mvaddstr(cur->y,cur->x,cur->os);
	c = startcom;
	for (;;) {
		help("");
		switch (c) {
		case K_HOME:			/* Use these as commit */
		case K_HOMED:
			break;
		case K_RETURN:			/* activate command */
			if (cur == 0)
				break;
			c = cur->activ8;
			continue;
		case 's':
			setoption(cur = OSELECT);
			help(cur->help);
			ss = select();
			goto search;
		case 'f':
			setoption(cur = OFIND);
			help(cur->help);
			ss = findrec();
	search:
			if (ss == 0) {
				help("No records match");
				bell();
				endsearch();
				break;
			}
			if (ss < 0) {
				endsearch();
				help("");
				break;
			}
			showrec();
			cur = NEXT;
			setoption(cur = NEXT);
			help("");
			break;
		case '-':
			if (mode == 0)
				goto nosearch;
			if (!nextrec(0)) {
				help("There is no previous record");
				bell();
				setoption(cur = NEXT);
			} else {
				showrec();
				setoption(cur = PREV);
				help("");
			}
			break;
		case '+':
			if (mode == 0) {
	nosearch:		help("You are not searching");
				break;		     /* Clear area */
			}
			if (!nextrec(1)) {
				help("There is no next record");
				bell();
				setoption(cur = PREV);
			} else {
				showrec();
				setoption(cur = NEXT);
				help("");
			}
			break;
		case 'q':
			setoption(cur = QUIT);
			finish();
			exit(0);
		case 'a':
			setoption(cur = ADD);
			help(cur->help);
			add();
			break;
		case 'c':
			setoption(cur = CHANGE);
			help(cur->help);
			changerec();
			setoption(cur = ADD);
			break;
		case 'd':
			setoption(cur = DUPLIC8);
			help(cur->help);
			duplicate();
			break;
		case 'r':
			setoption(cur = REMOVE);
			help(cur->help);
			deleterec();
			setoption(cur = OFIND);
			break;
		case 'p':
			setoption(cur = OPRINT);
			printsel();
			setoption(cur = OFIND);
			break;
		case K_LEFT:
			if (--cur < OFIND) {
				while ((++cur)->y >= 0)
					;
				cur--;
			}
			goto set;
		case ' ':
		case K_TAB:
		case K_RIGHT:
			cur++;
			if (cur->y < 0)
				cur = OFIND;
			goto set;
		case K_UP:
			if (cur >= OSELECT) {
				cur -= OSELECT - OFIND;
			}
			goto set;
		case K_DOWN:
			if (cur < OSELECT)
				cur += OSELECT - OFIND;
			goto set;

		set:	setoption(cur);
			break;
		default:
			help("That has no meaning here");
			bell();
			setoption(cur = OFIND);
			break;
		}
		mv_cur(cur->y,cur->x);
		if ((c = kb()) > 0)
			c = Tolower(c);
	}
}

setoption(op)
struct option *op;
{
	static struct option *lo = 0;

	if (lo == op)
		return;
	if (lo != 0)
		mvscr_cattr(lo->y,lo->x,A_HALF,strlen(lo->os));
	mvscr_cattr(op->y,op->x,A_REVERSE,strlen(op->os));
	mv_cur(op->y,op->x);
	lo = op;
}

/*
 *	Delete the current record
 */
deleterec()
{
	if (haverec) {
		endsearch();
		freer();
		forgetrec();
	} else {
		help("Nothing to remove !");
		bell();
	}
}

/*
 *	"Forget" any current record
 */
forgetrec()
{
	register field	*fp;
	register char	*cp, *ep;
	extern link recno;

	endsearch();
	for (fp = f ; fp < f + NFIELD ; fp++) {
		for (
			cp = fp->ptr, ep = fp->ptr+fp->sz;
			cp < ep;
		)
			*cp++ = '\0';
		fp->wasx = TNONE;	/* Say it wasn't indexed */
	}
	showrec();
	haverec = 0;
	recno = 0L;
}

/*
 *	Add a new record
 */
add()
{
	forgetrec();
	haverec = 1;
	change();
	help("");
	if (addrecord())
		return;
	help(reason);
	bell();
}

changerec()
{
	if (haverec) {
		change();
		help("");
		if (writerecord())
			return;
		help(reason);
		bell();
		return;
	}
	help("No-one to change !");
	bell();
}

duplicate()
{
	if (haverec) {
		change();
		help("");
		if (addrecord())
			return;
		help(reason);
		bell();
	}
	else
		add();
}
