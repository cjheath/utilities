#include	"design.h"

int	y,x;
int	Lines;
int	NFIELD, NTEXT;
unsigned short RECSIZ;
field	*f;
struct	text	*text;
char	*arg = 0;

struct	data	data[NDATA];
short	ndata;

char * getcopy();

main(argc,argv)
int	argc;
char	**argv;
{
	register char	*file;
	register fd;

	if (argc > 1)
		file = argv[1];
	else if ((file = getenv("WOT")) == 0)
		file = "phone";
	file = mkfname(file,"",".def");
	if ((fd = open(file,0)) >= 0) {
		printf("%s: file exists\n",file);
		exit(1);
	}
	if ((f = (field *)malloc(sizeof(field)*100)) == NULL
	 || (text = (struct text *)malloc(sizeof(struct text)*200)) == NULL) {
		perror(argv[0]);
		exit(1);
	}
	initscr();
	Lines = LINES - 5;	/* five lines spare */
	edit();
	process();
	wrtscr(file);
	move(LINES-1,0);
	refresh();
	endwin();
	printf("%s: %d data fields, %d text entries\n",file,NFIELD,NTEXT);
	exit(0);
}

edit()
{
	register int c;
	register int i;
	register int fn;
	char dline[80];

	y = x = 0;
	erase();
	sfill(Lines,0,80,'=');
	mvaddstr(Lines+1,0, "Arrow keys (^H^J^K^L) to move, INSERT (^A) = add a field");
	mvaddstr(Lines+2,0, "END (^E) = finish, DELETE (^X) = remove a field");
	help("");
	noecho(); nonl(); crmode();
	for (;;) {
		if ((fn = isfield()) == ndata) {
			sprintf(dline,"line %2d col %2d, %2d fields",y,x,ndata);
		} else {
			sprintf(dline,"line %2d col %2d, %2d fields     field[%1c%2d] size %2d" ,y,x,ndata,data[fn].d_n,fn,data[fn].d_s);
		}
		mvaddnstr(LINES-1,0,dline,78);
		help("");
		switch (c = kb()) {
		case UP:
			if (y == 0)
				goto berr;
			y--;
			continue;
		case GO:
			x = 0;
		case DOWN:
			if (y == Lines-1)
				goto berr;
			y++;
			continue;
		case RIGHT:
			if (x == COLS-2)
				goto berr;
			x++;
			continue;
		case LEFT:
			if (x == 0)
				goto berr;
			x--;
			continue;
		case END:
			break;
		case INSERT:
			newdata();
			continue;
		case DELETE:
			remove();
			continue;
		default:
			if (x >= COLS-1)
				goto berr;
			if (c < 0) {
				help("That has no meaning here");
				continue;
			}
			/*
			 *	Don't add the char if it would clobber a field
			 */
			for (i = 0; i < ndata; i++) {
				if (y == data[i].d_y
				 && x > data[i].d_x
				 && x < data[i].d_x+4) {
					bell();
					goto cont;
				}
			}
			if (c == ':' || c == '*' || c == '#' || c == '@')
				help("Can't use any of :*#@ in text");
			else {
				addch(c);
			}
		cont:	x++;
			continue;
		}
		break;
	berr:	bell();
		continue;
	}
}

help(s)
char	*s;
{
	if (!s)
		s = "";
	attrib(FG(BLACK)+BG(WHITE));
	mvaddnstr(LINES-2,0,s,78);
	attrib(FG(WHITE)+BG(BLACK));
	move(y,x);
	refresh();
}

newdata()
{
	register i;
	register c;
	register ip = 0;

	if (x > COLS-3)
		x = COLS-3;
	for (i = 0; i < ndata; i++) {
		if (data[i].d_y == y && data[i].d_x < x+4 && data[i].d_x > x-4) {
			bell();
			return;
		}
	}
help("Specify indexing type -> : = none, * = simple, # = word, @ = phonetic");
	while ((c = kb()) != ':' && c != '*' && c != '#' && c != '@')
		bell();
	help("");
	mvaddch(y,x,c);
	x += 2;
	data[ndata].d_x = x;
	data[ndata].d_y = y;
	data[ndata].d_n = c;
	for (;;) {
		mvprintw(LINES-1,0,"line %2d col %2d, %2d fields     field[%1c%2d] size %2d" ,y,x+ip,ndata,data[ndata].d_n,ndata,ip+1);
		mvaddch(y,x+ip,'_');
		mv_cur(y,x+ip);
		c = kb();
		if (c == RIGHT) {
			if (ip < COLS-x) {
				ip++;
			}
			continue;
		} else {
			if (c == LEFT) {
				if (ip > 0) {
					mvaddch(y,x+ip,' ');
					ip--;
				}
				continue;
			}
		}
		/* Command char */
		break;
	}
	help("");
	data[ndata].d_s = ip + 1;
	ndata++;
}

isfield()
{
	register i;

	for (i = 0; i < ndata; i++) {
		if (y == data[i].d_y && x >= data[i].d_x && x <= data[i].d_x+data[i].d_s) {
			break;
		}
	}
	return (i);
}

remove()
{
	register i;

	i = isfield();
	if (i == ndata) {	/* Not on any data field */
		bell();
		return;
	}
	mvaddnstr(data[i].d_y,data[i].d_x,"    ",data[i].d_s);
	while (i < ndata-1) {
		data[i].d_x = data[i+1].d_x;
		data[i].d_y = data[i+1].d_y;
		data[i].d_n = data[i+1].d_n;
		data[i].d_s = data[i+1].d_s;
		i++;
	}
	ndata--;
}

cdata(d1,d2)
struct	data	*d1, *d2;
{
	register d;

	/* Order with the Left side before the right side */

	/***
	if (d = (d1->d_x < COLS/2) - (d2->d_x < COLS/2))
		return d;
	 ***/
	if (d = d1->d_y - d2->d_y)
		return d;
	return d1->d_x - d2->d_x;
}

process()
{
	register struct	data	*d = data;
	char	buf[140];
	char	*bp;
	register c;

	/* sort the data entries */
	qsort(data,ndata,sizeof(struct data),cdata);

	NFIELD = NTEXT = RECSIZ = 0;
	for (y = 0; y < Lines; y++) {
		for (x = 0; x < COLS; x++) {
			register rx = x;

			if (d < data+ndata && y == d->d_y && x == d->d_x) {
				/* Data entry */
				f[NFIELD].x = x;
				f[NFIELD].y = y;
				f[NFIELD].dfltx = 0;
				f[NFIELD].sz = d->d_s;
				if (d->d_n == '*')
					f[NFIELD].dfltx = TSIMPLE;
				if (d->d_n == '#')
					f[NFIELD].dfltx = TWORD;
				if (d->d_n == '@')
					f[NFIELD].dfltx = TPHON;
				x += d->d_s;
				while (++x < COLS)
					if (mvinch(y,x) > ' ')
						break;
				x--;
				d++;
				if (f[NFIELD].sz <= 0)
					continue;
				RECSIZ += f[NFIELD++].sz + 1;
			} else if ((c = mvinch(y,x)) > ' ') {
				/* Text entry */
				bp = buf;
				while (x < COLS) {
					if (y == d->d_y && x == d->d_x)
						break; /* Hit data field */
					c = mvinch(y,x++);
					if (c > ' ')
						*bp++ = c;
					else if (mvinch(y,x) > ' ')
						*bp++ = ' ';
					else
						break;
				}
				x--;
				if (bp[-1] == ' ')
					bp--;
				*bp = '\0';
				text[NTEXT].x = rx;
				text[NTEXT].y = y;
				text[NTEXT++].s = getcopy(buf);
			}
		}
	}
}

char *
getcopy(s)
char	*s;
{
	register char	*r = malloc(strlen(s)+1);

	if (r == NULL) {
		endwin();
		perror("getcopy");
		exit(1);
	}
	strcpy(r,s);
	return (r);
}
