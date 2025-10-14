/*
 *	Print code for WOT
 */
#include	"wot.h"

#ifdef	unix
#define	PIPE		/* Pipe output to lpr if requested */
#endif

#define LINESIZE	132

typedef struct {
	short y;
	short x;
	char *t;
}	form;

#define OFNSIZ	40
#define	EXTSIZ	8

form		*formi = 0;
unsigned	nfi;
int		formout;
long		lseek();

printsel()
{
	extern	char	*dbname;
	static	char	formext[EXTSIZ+2] = ".";
	static	char	lastform[EXTSIZ+2];
	static	char	*fn;
	static	char	file[OFNSIZ+1];
	char	answer[3];
	register fd;

	if (mode == 0) {
		help("Please do a FIND or SELECT first so I know what to print");
		return;
	}
	if (!startsearch(mode)) {
		help("Nothing selected");
		return;
	}
	/*
	 *	Get form file
	 */
	scr_attr(A_NORMAL);
	mvaddstr(HELPY,0,"Form  name  ?");
	mvaddstr(HELPY,FINDX,formext+1);
	if (rtext(HELPY,FINDX,EXTSIZ,PRINT,formext+1) != K_RETURN)
		goto out;
	if(strcmp(formext,lastform)) {		/* New form file */
		if (fn)
			free(fn);
		fn = mkfname(dbname,"",formext);
		if (!getform(fn)) {
			forgetrec();
			return;
		}
		strcpy(lastform,formext);
	}
	/*
	 *	Get output file
	 */
	mvaddstr(HELPY,0,"File is ");
	mvaddnstr(HELPY,8,"Line Printer",FINDX+EXTSIZ-8);
	*file = '\0';
	if (rtext(HELPY,8,OFNSIZ,CLR|PRINT,file) != K_RETURN)
		goto out;
	if (*file != '\0' && (fd = open(file,RWMODE)) >= 0) {
		close(fd);
		mvaddnstr(HELPY,0,"Overwrite ?",7+OFNSIZ);
		bell();
		if (rtext(HELPY,11,2,ALPHA,answer) != K_RETURN
		 || Tolower(answer[0]) != 'y')
			goto out;
	}
	if (pfile(file)) {	  /* output file */
		do	pform();
		while (nextrec(1));
#ifdef	PIPE
		if (*file != '\0')
			close(formout);
		else if (closep(formout))
			help("Print spooler failed");
#else
		close(formout);
#endif
	}
	/*
	else {
		endsearch();
		forgetrec();
		return;
	}
	 */
	endsearch();
   out: sfill(HELPY,0,80,' ');
	forgetrec();
}

#undef	isspace
#define	isspace(c)	((c) == ' ' || (c) == '\t')

getform(ff)
char *ff;
{
	int	fd;
	int	y;
	int	x;
	char	*bp, *ep;
	char	*where;
	int	nf;
	static	char	*sbuf = 0;
	unsigned	sbufsize;

	if ((fd = open(ff,0)) < 0) {
		help("Cannot open form file");
		return 0;
	}
	/* find size of form file */
	sbufsize = (unsigned)lseek(fd,0L,2);
	lseek(fd,0L,0);
	if (sbuf)
		free(sbuf);
	/* get space for form file */
	if ((sbuf = calloc(1,sbufsize)) == 0) {
		help("No space for form");
		close(fd);
		return 0;
	}
	sbufsize = read(fd,sbuf,sbufsize);

	/* Verify we have a forms file */
	if (sbufsize < 6 || strncmp("FORM=",sbuf,5)) {
		/* Not a forms file */
		help("Not a forms file");
		close(fd);
		return 0;
	}

	/* Count lines in forms file */
	for (bp = sbuf, nfi = 0; bp < sbuf+sbufsize; bp++) {
		if (*bp == '\n')
			nfi++;
	}
	if (formi)
		free(formi);
	if ((formi = (form *)calloc(nfi,sizeof(form))) == 0) {
		help("No room for form table");
		close(fd);
		return 0;
	}

	/* skip first line */
	bp = sbuf;
	while (*bp++ != '\n')
		;
	nfi = 0;
	ep = sbuf+sbufsize;
	while (bp < ep) {
		while (bp < ep && isspace(*bp))
			bp++;
		y = atoi(bp);
		while (bp < ep && isdigit(*bp))
			bp++;
		while (bp < ep && isspace(*bp))
			bp++;
		x = atoi(bp) - 1;
		while (bp < ep && isdigit(*bp))
			bp++;
		if (isspace(*bp))	/* Skip one space */
			bp++;
		where = bp;
		while (*bp++ != '\n')
			;
		bp[-1] = '\0';          /* Clobber newline */
		if (y < 1)
			return help("Row numbers start at one"), 0;
		if (x < 0)
			return help("Column numbers start at one"), 0;
		if (x >= LINESIZE)
			return help("Requested line too long"), 0;

		if (isdigit(*where)) {
			if ((nf = atoi(where)) < 0  || nf >= NFIELD) {
				help("Invalid field number in forms file");
				return 0;
			}
			where = f[nf].ptr;
		}

		formi[nfi].y = y;
		formi[nfi].x = x;
		formi[nfi].t = where;
		nfi++;
	}
	close(fd);
	return 1;
}

pform()
{
	form	*formp;
	int	ln;
	int	pad;
	char	*c;
	int	lp;

	printch(lp = 0,'\0');
	for (formp = formi, ln = 1; formp < &formi[nfi]; formp++) {
		if (ln > formp->y)	/* Lines out of order */
			continue;
		while (ln < formp->y) {	/* Blank lines */
			printch(lp,'\0');
			printline();
			ln++;
			printch(lp = 0,'\0');
		}
		if (ln == formp->y) {
			pad = formp->x - lp;
			if (pad > 0)
				while (pad--)
					printch(lp++,' ');
			else if (pad < 0)
#ifdef	OVER
				lp += pad;	/* Overwrite previous data */
#else
				printch(lp++,' ');	/* Append to data */
#endif
			c = formp->t;
			while (*c)
				printch(lp++,*c++);
		}
	}
	printch(lp,'\0');
	printline();
}

pfile(file)
char	*file;
{
#ifdef	PIPE
	if (*file == '\0') {
		if ((formout = openp()) < 0) {
			help("Can't send to lpr");
			return 0;
		}
		return 1;
	}
#endif
	if ((formout = creat(file, 0666)) < 0) {
		help("Can't create output file\n");
		return 0;
	}
	mvaddstr(HELPY,0,"Printing to ");
	mvaddstr(HELPY,12,file);
	refresh();
	return 1;
}

char	line[LINESIZE];

printch(lp,c)
char	c;
{
	if (lp >= 0 && lp < LINESIZE)
		line[lp] = c;
	return c;
}

printline()
{
	write(formout,line,strlen(line));
	write(formout,"\n",1);
}

#ifdef	PIPE
static	prpid;

openp()
{
	char	chuck[256];
	int	p[2];

	if (pipe(p) < 0)
		return -1;
	switch (prpid = fork()) {
	case -1:
		close(p[0]);
		close(p[1]);
		return -1;
	case 0:	/* Child */
		close(0);
		close(p[1]);
		dup(p[0]);
		/* Try hard ! */
		execlp("lpr","lpr",(char *)0);
		execlp("lp", "lp",(char *)0);
		execlp("opr","opr",(char *)0);
		while (read(0,chuck,256) > 0)	/* chuck output away */
			;
		exit(1);
	default: /* Parent */
		close(p[0]);
		return p[1];
	}
}

closep(fd)
{
	int	status;
	int	w;

	close(fd);
	while ((w = wait(&status)) != -1 && w != prpid)
		;
	return status;
}
#endif
