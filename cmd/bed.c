/*
 *	Patch a file.
 *	Easier than adb for patching binaries.
 *
 *	Author: Clifford Heath, Hewlett Packard Australian Software Operation.
 *		(uucp, mail: [hpfcla!]hpausla!cjh, ACSnet: cjh@hpausla.oz)
 *
 *	bed command format:
 *	[addr] [w] [format] [length] [values]
 *	/[string]
 *	
 *	Addr and values may be specified as NNN (decimal) 0NNN (octal) or
 *	0xNNN (hexadecimal). Any omitted field defaults to no change.
 *
 *	addr is the address in the file.
 *	w specifies writing (values may be specified or patch will prompt)
 *	format is [s d o x]: string, decimal, octal and hex.
 *	length is [1 2 4] (not for strings).
 *	Null command repeats last read with increment.
 *
 *	/string searches from current position for string with wraparound.
 *	/	repeats last search.
 *	Null command after search displays string.
 *
 *	Writing strings writes characters until
 *	eof is seen (one or two ^D's) (N.B. Newlines included!)
 *	To write a null-terminated string, use:
 *	->		ws			... Write a string.
 *	String:		string^D^D		... String with no newline.
 *	->		wb 0			... Null byte.
 *
 *	The prompt contains the current address in the same format as the last
 *	input value or address.
 *
 *	$Header: /Users/cjh/src/dormant/cmd/RCS/bed.c,v 1.1 1987/01/07 09:53:29 cjh Exp $
 */
#include	<sys/types.h>
#include	<sys/stat.h>
#include	<stdio.h>

#define	MAX	256
typedef	unsigned short	type_2b;
typedef	unsigned long	type_4b;

int	fd;
long	size;
long	addr;
int	length;
int	incr;		/* Increment */
int	format = 's';
int	informat = 'd';
int	readonly = 0;
char	*lp, line[80];
char	*file;
struct	stat	statb;
union
{
	unsigned char	buf1[MAX+1];
	type_2b		buf2[MAX/2];
	type_4b		buf4[MAX/4];
}
	xbuf;
#define	buf	xbuf.buf1

long	getnum();
void	value();
char	*strchr();
char	*putnum();

main(argc, argv)
char	**argv;
{
	register c;

	if (argc < 2)
		exit(0);

	if ((fd = open(file = argv[1], 2)) < 0)
	{
		if ((fd = open(file = argv[1], 0)) < 0)
		{
			perror(file);
			exit(1);
		}
		readonly = 1;
		printf("Readonly ");
	}
	fstat(fd, &statb);
	printf("%ld bytes\n", size = statb.st_size);

	while (printf("%s->", putnum(informat, addr)), gets(lp = line))
	{
	again:
		skip();
		switch (c = *lp++)
		{
		case '0': case '1': case '2': case '3': case '4':
		case '5': case '6': case '7': case '8': case '9':
			lp--;
			addr = getnum();
			if (addr < 0 || addr >= size)
			{
				printf("%ld is out of range\n", addr);
				addr = 0;
				continue;
			}
			incr = 0;
			if (*lp != '\0')
				goto again;
		case '\0':
			addr += incr;
			value();
			break;

		case 'o':
		case 'd':
		case 'x':
		case 's':
			format = c;
			if (*lp >= '1' && *lp <= '8')
			{
				length = *lp-'0';
				lp++;
			}
			if (*lp == '/')
			{
				lp++;
				search();
				break;
			}
			value();
			break;

		case 'w':
			if (readonly)
			{
				printf("Readonly\n");
				break;
			}
			if (*lp == 'o' || *lp == 'd' || *lp == 'x')
				format = *lp++;

			if (*lp >= '1' && *lp <= '8')
			{
				length = *lp-'0';
				lp++;
			}
			else if (*lp == 's')
				lp++, format = 's';
			wvalue();
			break;

		case '/':	/* Search */
			format = 's';
			search();
			break;

		case 'n':	/* Next */
		default:
			printf("Huh?\n");
		}
	}
	printf("\n");
}

skip()
{
	while (*lp == ' ' || *lp == '\t')
		lp++;
}

/*
 *	Get a number from the global line buffer.
 */
long
getnum()
{
	long	t = 0;
	long	base = 10;
	long	digit;
	char	*udig = "0123456789ABCDEF";
	char	*ldig = "0123456789abcdef";

	informat = 'd';
	if (*lp == '0')
	{
		informat = 'o';
		base = 8;
		if (*++lp == 'x')
		{
			lp++;
			informat = 'x';
			base = 16;
		}
	}
	while ((digit = strchr(udig, *lp) - udig) >= 0 && digit < base
	    || (digit = strchr(ldig, *lp) - ldig) >= 0 && digit < base)
	{
		t = t*base + digit;
		lp++;
	}
	return t;
}

/*
 *	Get a value from the file and print it.
 *	format is s d x o
 *	length is used if it's sensible.
 */
void
value()
{
	char	*lp;
	long	t;
	char	*bp = (char *)buf+MAX;

	if (format == 's')
		length = MAX;
	else if (length != 1 && length != 2 && length != 4)
		/* Default length */
		length = sizeof(int);

	lseek(fd, addr, 0);
	if ((length = read(fd, buf, length)) < 0)
	{
		perror(file);
		return;
	}

	if (length == 0)
	{
		printf("End of file\n");
		return;
	}

	buf[length] = 0;

	if (format == 's')	/* String */
	{
		printf("%s\n", buf);
		incr = strlen(buf);
		if (incr < MAX)
			incr++;		/* Skip past null */
		else
			printf("(continues)\n");
		return;
	}

	incr = length;

	switch (length)
	{
	case 1:		t = xbuf.buf1[0]; break;
	case 2:		t = xbuf.buf2[0]; break;
	case 4:		t = xbuf.buf4[0]; break;
	default:	printf("Bad length\n"); return;
	}

	printf("%s\n", putnum(format, t));
}

/*
 *	Convert a numeric value t to a string using format
 */
char *
putnum(format, t)
char	format;
long	t;
{
	static	char	num[20];
	register char	*bp = num+20;
	int	base;

	*--bp = '\0';
	switch (format)
	{
	case 'd':
		base = 10;
		break;
	case 'o':
		base = 8;
		break;
	case 'x':
		base = 16;
		break;
	default:	printf("Invalid base\n"); return;
	}

	do {
		*--bp = "0123456789ABCDEF"[t%base];
		t /= base;
	} while (t);

	if (base == 16)
		*--bp = 'x';
	if (base != 10)
		*--bp = '0';

	return bp;
}

/*
 *	Get values and write a value to the file.
 */
wvalue()
{
	long	t;

	if (format != 's')
	{
		while (nextword())
		{
			t = getnum();
			pvalue(t, length);
		}
	}
	else
	{	/* format == 's' */
		if (*lp == ' ' || *lp == '\t')
			lp++;
		if (*lp == '\0')
		{
			printf("String:");
			while ((t = getchar()) != EOF)
			{
				pvalue(t, 1);
				if (t == '\n')
					printf("More:");
			}
			printf("\n");
		}
	}
}

/*
 *	Put a value to the file.
 */
pvalue(value, len)
long	value;
{
	lseek(fd, addr, 0L);

	switch (len)
	{
	case 1:	xbuf.buf1[0] = value; write(fd, xbuf.buf1, 1); break;
	case 2: xbuf.buf2[0] = value; write(fd, xbuf.buf2, 2); break;
	case 4: xbuf.buf4[0] = value; write(fd, xbuf.buf4, 4); break;
	default:
		printf("Bad length\n");
		return 0;
	}
	addr += len;
	return 0;
}

/*
 *	Get words from input for file.
 */
nextword()
{
	skip();
	if (*lp == '\0')
	{
		printf("Values: ");
		if (gets(line) == 0)
			*line = '\0';
		lp = line;
		skip();
		if (*lp == '\0')		/* Got nothing */
		{
			printf("\n");
			return 0;
		}
	}
	return 1;
}

char	searchstr[80];
int	slen;		/* Length of data in search buffer */

/*
 *	Get search values and do the search.
 */
search()
{
	register i;
	long	start, end;

	incr = 0;
	if (format != 's')
	{
		printf("Sorry, can't search for numbers yet\n");
		return;
	}
	length = strlen(lp);
	if (length)
		strcpy(searchstr, lp);
	else
	{
		length = strlen(searchstr);	/* Use prev string */
		addr++;				/* Don't find same string */
	}

	start = addr;
	end = size;

again:
	/*
	 *	Search from start to end.
	 */
	while (addr < end)
	{
		if (lseek(fd, addr, 0) != addr)
		{
			perror(file);
			return;
		}
		slen = read(fd, buf, MAX);
		if (slen < 0)
		{
			perror(file);
			return;
		}
		if (slen == 0)
			break;
		for (i = 0; i < slen; i++)
			if (buf[i] == searchstr[0])
				if (try(addr+i))
					return;
		addr += slen;
	}

	if (start != 0)
	{
		end = start;
		start = 0;
		addr = 0;
		goto again;
	}
	printf("Not found\n");
}

/*
 *	Try to match searchstr
 */
try(a)
long	a;
{
	char	sb[80];

	lseek(fd, a, 0);
	if (read(fd, sb, length) < length
	 || strncmp(sb, searchstr, length))
		return 0;
	printf("Found.\n");
	addr = a;
	return 1;
}
