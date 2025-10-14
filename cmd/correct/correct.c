/*
 *	Correct spelling errors
 */
static char *rcsid = "$Header: correct.c,v 1.7 88/05/22 16:07:08 cjh Exp $";

#include	<sys/types.h>
#include	<sys/stat.h>
#include	<stdio.h>
#include	<fcntl.h>
#include	<signal.h>
#include	<ctype.h>
#include	<string.h>
#include	<errno.h>

#ifndef	SPELL_FILE
#define	SPELL_FILE	"correct.hash"
#endif

/*
 *	Private dictionary name (goes in $HOME)
 */
#ifndef	PRIV_NAME
#define	PRIV_NAME	".correct.dict"
#endif

#define	WORD_MIN	2	/* Minimum size of a word */
#define	WORD_MAX	32	/* Maximum size of a word */
#define	LINE_MAX	256	/* Maximum size of an input line */
#define	MAYBES		10
#define	coutc(c)	(outf ? outc(c) : 0)

char		*htab;
unsigned long	hval;
long		size;		/* Size in bits */
long		bsize;		/* Size in bytes */
FILE		*fp;		/* Input file */
FILE		*outf;		/* Output file */
FILE		*talkf = stderr;/* Terminal output to user */
int		to_eof;		/* Copy file til eof */
int		showname;	/* Display the name of the file */
int		canwrite;	/* Can we write back the hash table? */
int		added, changes;
int		deleted;	/* Just deleted a word */
char		*tmpname;
char		*backup;
char		*myname;
char		resp[LINE_MAX];
int		reqfd = -1;	/* Log file for requested dictionary additions*/
int		privfd = -1;	/* Private dictionary */
int		quotes;		/* Inside quotes? */

int		interrupt();

char		*malloc();
char		*getenv();

main(argc, argv)
char	**argv;
{
	signal(SIGINT, interrupt);
	signal(SIGQUIT, interrupt);
	setvbuf(stderr, (char *)0, _IOLBF, 0);	/* Stderr line buffered */

	myname = argv[0];
	if (strchr(myname, '/'))
		myname = strrchr(myname, '/')+1;

	init();			/* Read main dictionary */
	get_priv();		/* Read private dictionary */
	get_other();		/* Read any other dictionaries */
	showname = argc > 2;

	if (argc <= 1 || strcmp(myname, "spell") == 0)
	{
		/*
		 *	If neither input nor output are ttys and
		 *	we're not called "spell" then
		 *	do a filter operation that'll work from ! cmd in vi.
		 */
		if (!isatty(0) && !isatty(1) && strcmp(myname, "spell"))
			correct_filter();
		else
		{
			if (argc > 1)
				while (--argc)
					spell_file(*++argv);
			else
			{
				fp = stdin;
				spell();
			}
		}
	}
	else
	{
		while (--argc)
			correct_file(*++argv);
	}

	if (canwrite && added)
		writeback();

	exit(0);
}

interrupt()
{
	if (tmpname)
		unlink(tmpname);
	puts("\nFile restored");
	exit(1);
}

init()
{
	register	fd;
	struct stat	sb;

	canwrite = access(SPELL_FILE, 02) == 0;

	if ((fd = open(SPELL_FILE, 0)) < 0 || fstat(fd, &sb) < 0)
	{
		perror(SPELL_FILE);
		exit(1);
	}

	bsize = sb.st_size - sizeof(size);
	if ((htab = malloc(bsize)) == 0)
	{
		fprintf(talkf, "Can't get memory\n");
		exit(1);
	}

	if (read(fd, &size, sizeof(size)) != sizeof(size)
	 || read(fd, htab, bsize) != bsize)
	{
		perror(SPELL_FILE);
		exit(1);
	}
}

writeback()
{
	register fd;

	if (!isatty(0))
		return;
	fprintf(talkf, "Write back your added words? ");
	if (!gets(resp) || *resp != 'y' && *resp != 'Y')
		return;

	if ((fd = creat(SPELL_FILE, 0666)) < 0
	 || write(fd, &size, sizeof(size)) != sizeof(size)
	 || write(fd, htab, bsize) != bsize)
	{
		perror(SPELL_FILE);
		exit(1);
	}
	close(fd);
}

/*
 *	Output spelling errors in named file.
 */
spell_file(file)
char	*file;
{
	if (strcmp(file, "-") == 0)
	{
		fp = stdin;
		spell();
		return;
	}

	/*
	 *	Open input file.
	 */
	if ((fp = fopen(file, "r")) == NULL)
	{
		perror(file);
		return;
	}
	spell();
	fclose(fp);
}

/*
 *	Output spelling errors in open file.
 */
spell()
{
	char	word[WORD_MAX+1];

	quotes = 0;
	while (getword(word))
		if (strlen(word) >= WORD_MIN && !good(word))
			puts(word);
}

/*
 *	Get hold of terminal as standard input and use old stdin for text.
 *	Useful if you say in vi !}correct to correct a paragraph.
 */
correct_filter()
{
	register fd;

	/*
	 *	Duplicate standard input to another file pointer
	 *	and open /dev/tty on stdin.
	 */
	if ((fd = dup(0)) < 0 || (fp = fdopen(fd, "r")) == NULL)
	{
		perror("stdin");
		return;
	}
	if (freopen("/dev/tty", "r", stdin) == NULL
	 || (talkf = fopen("/dev/tty", "w")) == NULL)
	{
		perror("/dev/tty");
		return;
	}

	fprintf(talkf, "\n");

	outf = stdout;

	correct();
}

/*
 *	Correct a file.
 */
correct_file(file)
char	*file;
{
	char		*cp;

	if (strcmp(file, "-") == 0)
	{
		correct_filter();
		return;
	}

	changes = 0;		/* File not changed */
	tmpname = malloc(strlen(file)+14);
	backup = malloc(strlen(file)+3);
	if (!backup || !tmpname)
	{
		fprintf(talkf, "Can't get memory\n");
		exit(1);
	}

	/*
	 *	Open input file.
	 */
	if ((fp = fopen(file, "r")) == NULL)
	{
		perror(file);
		return;
	}

	/*
	 *	Make temporary file name.
	 */
	strcpy(tmpname, file);
	if (!(cp = strrchr(tmpname, '/')))
		cp = tmpname;
	else
		cp++;
	strcpy(cp, "spellXXXXXX");
	mktemp(tmpname);

	/*
	 *	Make backup file name.
	 */
	strcpy(backup, file);
	for (
		cp = backup+strlen(backup)+1;
		cp >= backup+2 && cp[-2] != '/';
		cp--
	)
		cp[0] = cp[-2];
	cp[0] = 'B';
	cp[-1] = '.';

	/*
	 *	Create output file.
	 */
	if ((outf = fopen(tmpname, "w")) == NULL)
	{
		perror(tmpname);
		fclose(file);
		return;
	}
	if (showname)
		fprintf(talkf, "%s:\n", file);

	correct();

	commit(backup, file, tmpname);

	fclose(outf);
	free(tmpname);
	free(backup);
}

/*
 *	Install new file after correction, making a backup, if requested.
 */
commit(backup, old, new)
char	*backup, *old, *new;
{
	if (!changes)
	{
		fprintf(talkf, "No changes to file %s\n", old);
		unlink(new);
		return;
	}
	fprintf(talkf, "Commit changes to file %s? ", old);
	gets(resp);
	if (*resp != 'y' && *resp != 'Y')
	{
		unlink(new);
		return;
	}
	unlink(backup);		/* Blow away old backup */
	if (link(old, backup))	/* Link new backup */
	{		/* Failed */
		perror(backup);
		fprintf("%s not replaced\n", old);
		unlink(new);
		return;
	}
	unlink(old);		/* Blow away old file */
	link(new, old);		/* Link new file */
	unlink(new);		/* Remove extra link */
}

/*
 *	Correct file fp onto file outf.
 */
correct()
{
	register	c;
	char		buf[WORD_MAX+2];	/* fix() may change this! */

	zap_context();
	to_eof = 0;
	quotes = 0;
	while (getword(buf))
	{
		if (strlen(buf) >= WORD_MIN && !good(buf) && fix(buf))
			continue;	/* Don't output yet */

		outstr(buf);

		if (to_eof)
		{			/* Skip to end-of-file */
			while ((c = gc()) != EOF)
				putc(c, outf);
			break;
		}
	}
}

int	thisc;		/* Last char returned by gc(). */
int	lastc = '\n';	/* Char before the last one returned by gc(). /

/*
 *	Get a word.
 *	This routine has all kinds of smarts,
 *	including trying to skip TeX and nroff control sequences.
 */
getword(buf)
register char	*buf;
{
	register	c;
	register	apostrophe = 0;
	register char	*bp = buf;

	if (feof(fp))	/* We may have ignored eof if a word ended there */
	{
		thisc = '\n';
		return 0;
	}

again:
	/*
	 *	We deleted a word. Skip white space, throwing it away.
	 */
	if (deleted)
	{
		deleted = 0;
		while ((c = gc()) != EOF && (c == ' ' || c == '\t'))
			;
		ungc(c);
	}

	/*
	 *	Skip all kinds of non-word stuff,
	 *	copying it to the output file if there is one.
	 */
	while ((c = gc()) != EOF)
	{
		/*
		 *	Nroff and Troff control lines start with a dot.
		 *	This code skips them completely.
		 */
		if (lastc == '\n' && c == '.')
		{
			coutc(c);
			while ((c = gc()) != '\n')
				coutc(c);
		}
		else if (lastc == '\\' && c == '(')
		{
			/*
			 *	nroff embedded register reference.
			 *	We only handle the \(xx type here.
			 *	Others will be taken care of by TeX handling
			 */
			coutc(c);
			coutc(gc());
			coutc(gc());
			continue;
		}
		if (!isascii(c))
			coutc(c);
		else if (isalpha(c))
			break;
		else
		{
#define	two(a, b)	((a)<<8|(b))
			if (c == '\'' || c == '`')
			{
				switch (two(lastc == c, quotes))
				{
				case two(0, 0):	/* Open single quotes */
					quotes = 1;
					break;
				case two(0, 1):	/* Close single quotes */
					quotes = 0;
					break;
				case two(0, 2):	/* Part close double quotes */
					quotes = 1;
					break;
				case two(1, 0):	/* Open new single quotes */
					quotes = 1;
					break;
				case two(1, 1):	/* Single->double quotes */
					quotes = 2;
					break;
				case two(1, 2):	/* Part close double quotes */
					quotes = 1;
					break;
				}
			}

			coutc(c);
		}
	}

	if (c == EOF)
	{
		thisc = '\n';
		return 0;
	}

	/*
	 *	TeX escape sequences start with \x
	 *	where x is a letter (or digit?).
	 */
	if (lastc == '\\')
	{
		if (outf)
			outc(c);
		while (
			(c = gc()) != EOF
			&&
			isascii(c)
			&&
			(isalpha(c) || isdigit(c))
		)
			if (outf)
				outc(c);
		if (c == EOF)
		{
			thisc = '\n';
			return 0;
		}
		ungc(c);
		goto again;
	}

	/*
	 *	Now we have the first char of a real word.
	 *	Suck the word in!
	 */
	*bp++ = c;
	while (
		bp < buf+WORD_MAX
		&&
		(c = gc()) != EOF
		&&
		isascii(c)
		&&
		(
			isalpha(c)
			|| (!apostrophe && quotes == '\0' && c == '\'')
			|| c == '-'
		)
	)
	{
		if (c == '\'')
			apostrophe = 1;

		if (c == '-')
		{
			c = gc();
			if (isalpha(c))
				*bp++ = '-';
			else
			{
				ungc('-');	/* This will unget twice! */
				break;
			}
		}
		*bp++ = c;
	}
	ungc(c);		/* Put back the char that failed */

	*bp = '\0';	/* Null terminate output */

	return 1;
}

/*
 *	Input routines with redirection from a string.
 */
char	*redirect;		/* Read from here if set */
#define	PUSHMAX		10
int	push[PUSHMAX];
int	npush = 0;

gc()
{
	if (thisc)
		lastc = thisc;

	if (npush > 0)
		return push[--npush];

	if (redirect && *redirect)
		return thisc = *redirect++;
	redirect = 0;

	return thisc = getc(fp);
}

ungc(c)
{
	push[npush++] = c;
}

/*
 *	Tweak the word, saving any good words found, then ask
 *	the user what they want to do with the error:
 *	- Replace with one of the tweaked words (0-9),
 *	- Replace with some text (which will be checked)
 *	- Delete the word (Tab)
 *	- Add the word into the dictionary (. or +)
 *	- Allow the word this time (Blank line).
 *
 *	Talk goes to stderr in case stdout is redirected.
 */
fix(w)
char	*w;
{
	register char	*wp, *bp;
	register	i, c;
	register	len;
	register	nmaybe = 0;
	char		maybe[MAYBES][WORD_MAX+2];
	char		buf[WORD_MAX+2];
	static	char	fromstr[LINE_MAX];	/* Buffer for redirection */

	/*
	 *	show the word in context.
	 */
	in_context(w);

	/*
	 *	Try transposing letters
	 */
	for (i = 1, len = strlen(w); i < len && nmaybe < MAYBES; i++)
	{
		/*
		 *	Don't transpose a quote unless at end or second last.
		 */
		if (i < len-1 && (w[i] == '\'' || w[i-1] == '\''))
			continue;

		strcpy(buf, w);
		c = buf[i];
		buf[i] = buf[i-1];
		buf[i-1] = c;

		if (good(buf))
			if (!nmaybe || strcmp(maybe[nmaybe-1],buf) != 0)
				strcpy(maybe[nmaybe++], buf);
	}

	/*
	 *	Try deleting letters
	 */
	for (i = 0; i < len && nmaybe < MAYBES; i++)
	{
		if (w[i] == '\'')
			continue;	/* Don't delete a quote */
		if (i)
			strcpy(buf, w);
		strcpy(buf+i, w+i+1);

		if (good(buf))
			if (!nmaybe || strcmp(maybe[nmaybe-1],buf) != 0)
				strcpy(maybe[nmaybe++], buf);
	}

	/*
	 *	Try changing letters.
	 */
	for (wp = w; *wp && nmaybe < MAYBES; wp++)
	{
		if (*wp == '\'')
			continue;

		strcpy(buf, w);
		bp = buf+(wp-w);

		for (c = 'a'; c <= 'z' && nmaybe < MAYBES; c++)
		{
			*bp = c;

			if (good(buf))
			{
				if (isupper(*wp))
					*bp += 'A'-'a';		/* Now upper */
				if (!nmaybe || strcmp(maybe[nmaybe-1],buf) != 0)
					strcpy(maybe[nmaybe++], buf);
			}
		}
	}

	/*
	 *	Try inserting letters.
	 */
	for (i = 0; i <= len && nmaybe < MAYBES; i++)
	{
		/*
		 *	If there's a quote at last or secondlast place,
		 *	don't insert anything after it.
		 */
		if (w[i] == '\'' && i >= len-1)
			break;

		bp = buf+i;
		if (i)
			strcpy(buf, w);
		if (i < len)
			strcpy(bp+1, w+i);
		else
			bp[1] = '\0';

		for (c = 'a'; c <= 'z' && nmaybe < MAYBES; c++)
		{
			*bp = c;

			if (good(buf))
			{
				if (i < len && isupper(w[i])
				 || i && isupper(w[i-1]))
					*bp += 'A'-'a';		/* Now upper */
				if (!nmaybe || strcmp(maybe[nmaybe-1],buf) != 0)
					strcpy(maybe[nmaybe++], buf);
			}
		}
	}

	for (i = 0; i < nmaybe;)
	{
		fprintf(talkf, "%d: %s", i, maybe[i]);
		if (++i < nmaybe)
			fprintf(talkf, ", ");
	}

	fprintf(talkf, "? ");
	for (;;)
	{
		if (gets(resp) == NULL)
		{
			fprintf(talkf, "\n");
			to_eof = 1;
			return 0;
		}
		else if (isdigit(*resp) && *resp-'0' < nmaybe)
		{
			strcpy(w, maybe[*resp-'0']);	/* Selected a maybe */
			changes++;
			return 0;			/* Output the word */
		}
		else if (isalpha(*resp))
		{
			strcpy(redirect = fromstr, resp);
			changes++;
			return 1;			/* Check again! */
		}
		else switch (*resp)
		{
		case '\0':
			return 0;			/* Leave the word */

		case '\t':
			*w = '\0';			/* Delete the word */
			deleted = 1;
			changes++;
			return 0;

		case ',':				/* Add to private dict*/
			add_priv(w);
			add(w);
			return 0;

		case '+':				/* Add word */
#if	defined(REQ_FILE) || defined(REQ_MAIL)
			request_word(w);		/* Add to logfile */
#else
			fprintf(talkf, "Sorry, can't request addition\n");
#endif
		case '.':				/* Allow the word */
			add(w);
			return 0;

		default:
			fprintf(talkf, "Return\taccept word this time\r\n");
			fprintf(talkf, ".\taccept word this run\r\n");
			fprintf(talkf, ",\tadd word to private dictionary\r\n");
#if	defined(REQ_FILE) || defined(REQ_MAIL)
			fprintf(talkf, "+\trequest addition to system dictionary\r\n");
#endif
			fprintf(talkf, "Eof\tskip to end of file\r\n");
			fprintf(talkf, "Tab\tdelete word from text\r\n");
			if (nmaybe)
				fprintf(talkf, "0-9\treplace with suggested word\r\n");
			fprintf(talkf, "word(s)\treplace with word(s)\r\n");
			fprintf(talkf, "? ");
			continue;
		}
	}
}

#if	defined(REQ_FILE) || defined(REQ_MAIL)
/*
 *	Request that the word be added to the dictionary.
 *	This either appends the word to the logfile or mails the word(s)
 *	using the command REQ_MAIL.
 */
request_word(w)
char	*w;
{
	if (canwrite)
		return;		/* Easier to do this at the end! */

	if (reqfd < 0)
	{
#ifdef	REQ_MAIL
		/*
		 *	Send mail using command REQ_MAIL.
		 */
		FILE	*mailp;

		if ((mailp = popen(REQ_MAIL, "w")) != NULL
		 || (mailp = popen(REQ_MAIL2, "w")) != NULL)
			reqfd = fileno(mailp);
		else
			perror("Can't request addition");
#else
		/*
		 *	Open/Create the logfile
		 *
		 *	If you haven't got a 3-argument open then you'll
		 *	have to change this ... Try to get APPEND mode though.
		 */
		if ((reqfd = req_open(REQ_FILE, O_WRONLY|O_CREAT)) < 0)
			return;		/* Tough */
		chmod(REQ_FILE, 0666);	/* In case of umask */
#endif
	}

	append(reqfd, w);
}

#endif

/*
 *	Read in private dictionary.
 */
get_priv()
{
	if (privfd < 0 && !open_priv(0))
		return;
	if ((fp = fdopen(privfd, "r")) == NULL)
		return;		/* "Can't happen" */
	get_fp();
	/*
	 *		Don't close it, we want to be able to add words.
	fclose(pfp);
	 */
}

/*
 *	Read any dictionaries named by the environment variable DICTIONARY.
 */
get_other()
{
	register char	*dict;
	register char	*ed;

	for (dict = getenv("DICTIONARY"); dict && *dict; dict = ed)
	{
		/* Space or tab separate the filenames */
		for (ed = dict; *ed != '\0' && *ed != ' ' && *ed != '\t'; ed++)
			;
		if (*ed)
			*ed++ = '\0';
		get_file(dict);
	}
}

/*
 *	Read dictionary on file.
 */
get_file(file)
char	*file;
{
	if ((fp = fopen(file, "r")) == NULL)
	{
		perror(file);
		return;
	}
	get_fp();
	fclose(fp);
}

/*
 *	Read dictionary on open file fp.
 */
get_fp()
{
	char	w[LINE_MAX];

	while (fgets(w, LINE_MAX, fp))
		add(w);		/* Trailing newline is ignored by hash */
}

/*
 *	Add word to private dictionary.
 */
add_priv(w)
char	*w;
{
	if (privfd < 0 && !open_priv(O_CREAT))
		return;		/* Couldn't open/create */
	append(privfd, w);
}

/*
 *	Open/Create the private dictionary.
 */
open_priv(mode)
{
	char	*home, *priv;

	home = getenv("HOME");
	if (home)
	{
		if ((priv = malloc(strlen(home)+1+sizeof(PRIV_NAME))) == 0)
			return 0;
		strcpy(priv, home);
		strcat(priv, "/");
		strcat(priv, PRIV_NAME);
	}
	else
		home = PRIV_NAME;

	if ((privfd = req_open(priv, mode|O_RDWR)) < 0)
		return 0;
	return 1;	/* ok */
}

/*
 *	Create or open a log file or private dictionary.
 */
req_open(file, mode)
char	*file;
int	mode;
{
	register fd;

	/*
	 *	If you haven't got a 3-argument open then you'll
	 *	have to change this ... Try to get APPEND mode though.
	 */
	if ((fd = open(file, mode|O_APPEND, 0666)) < 0)
	{
		if (mode&O_CREAT || errno != ENOENT)
			perror(file);
	}
	return fd;
}

/*
 *	Append the word to file on fd. fd probably should be in O_APPEND mode.
 */
append(fd, w)
char	*w;
{
	char	*np;

	np = w+strlen(w);
	*np = '\n';
	/* lseek(fd, 0L, 2);		/* No need for this with APPEND mode. */
	if (write(fd, w, np-w+1) != np-w+1)
		perror("Request write failed");
	*np = '\0';
}

/*
 *	Output routines. Save recent output for context.
 */

char	context[79-WORD_MAX];		/* recent output */
int	ctxp;

outstr(str)
char	*str;
{
	while (*str)
		outc(*str++);
}

outc(c)
int	c;
{
	fputc(c, outf);
	if (isspace(c))
	{
		c = ' ';
		if (context[(ctxp+sizeof(context)-1)%sizeof(context)] == ' ')
			return;	/* Preceeding was space, so skip */
	}
	context[ctxp++] = c;
	if (ctxp >= sizeof(context))
		ctxp = 0;
}

zap_context()
{
	register char	*cp;

	for (cp = context; cp < context+sizeof(context); *cp++ = '\0')
		;
}

in_context(w)
char	*w;
{
	register i, c;

	for (i = 0; i < sizeof(context); i++)
	{
		c = context[(ctxp+i) % sizeof(context)];
		if (c == '\n' || c == '\t')
			c = ' ';
		else if (c == '\0')
			c = '~';		/* Start of file char */
		putc(c, talkf);
	}
	fprintf(talkf, "%s\n", w);
}

#include	"hash.c"
