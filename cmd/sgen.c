/*
 *	Script generator
 *
 *	Usage: sgen string ...
 *	string may contain:
 *	{ repeated stuff }	Repeat until eof or counter expiry.
 *	\{, \}			Real { and }.
 *	\I			Insert a line from standard input.
 *	\(n)			Insert a number counting from 1 to n.
 *				Missing n is huge.
 *	\e, \E			Escape.
 *	\H			Home cursor.
 *	\U, \D, \L, \R		Up Esc A, Down Esc B, Left Esc D, Right Esc C.
 *	\n, \r, \t, \b, \f	Newline, Carriage rtn, Tab, Backspace, Formfeed
 */
#include	<stdio.h>
#include	<sys/types.h>
#include	<sys/stat.h>

main(argc, argv)
char	**argv;
{
	int	fd;
	char	*run();
	char	*r, *or, *malloc();
	struct	stat	sb;

	if (argc < 2)
	{
		fprintf(stderr, "Usage: sgen string ...\n");
		exit(1);
	}
	argc--, argv++;
	while (argc--)
	{
		r = *argv++;
		if (fd = open(r, 0))
		{
			fstat(fd, &sb);
			or = r = malloc((int)sb.st_size);
			if (!r)
			{
				fprintf(stderr, "File too large\n");
				exit(1);
			}
			read(fd, r, (int)sb.st_size);
		}

		while ((r = run(r)) && *r != '\0')
			;

		if (fd >= 0)
		{
			close(fd);
			free(or);
		}
	}
	exit(0);
}

char	*
run(str)
char	*str;
{
	char	buf[512];
	int	counter = 0, cstart = 0;
	char	ctype;
	char	*loop = 0;
	char	*eloop = 0;

	while (*str) switch (*str)
	{
	case '\n':
		if (*++str != '\0')
		{
			out('\n');
			break;
		}
		str++;
	case '\0':
		return str;
	default:
		out(*str++);
		break;
	case '\\':
		switch (*++str)
		{
		case '\0':
				return str;
		case '{':	out(*str++); break;
		case '}':	out(*str++); break;
		case '<':
		case '(':	/* Counter */
				ctype = *str;
				if (!counter && !cstart)
				{
					/*
					 *	A new counter!
					 */
					cstart = 0;
					str++;
					while (*str >= '0' && *str <= '9')
						cstart = cstart*10 + *str++-'0';
					if (ctype == '(' && *str == ')'
					 || ctype == '<' && *str == '>')
						str++;
					counter = cstart-1;
					if (ctype == '(')
						outn(1);
					break;
				}

				/*
				 *	Skip the definition
				 */
				str++;
				while (*str >= '0' && *str <= '9')
					str++;
				if (ctype == '(' && *str == ')'
				 || ctype == '<' && *str == '>')
					str++;

				if (counter)
				{
					if (ctype == '(')
						outn(cstart- --counter);
					else
						--counter;
					break;
				}

				/*
				 *	Struck end of counter
				 */
				return eloop;

		case 'I':	if (feof(stdin) || gets(buf) == NULL)
					return eloop;
				str++;
				outs(buf);
				break;
		case 'e':
		case 'E':	out('\33'); str++; break;
		case 'H':	outs("\33h"); str++; break;
		case 'U':	outs("\33A"); str++; break;
		case 'D':	outs("\33B"); str++; break;
		case 'L':	outs("\33D"); str++; break;
		case 'R':	outs("\33C"); str++; break;
		case 'n':	out('\n'); str++; break;
		case 'r':	out('\r'); str++; break;
		case 't':	out('\t'); str++; break;
		case 'b':	out('\b'); str++; break;
		case 'f':	out('\f'); str++; break;
		}
		break;
	case '{':
		str++;
		if (loop)
			str = run(str);
		else
			loop = str;
		break;
	case '}':
		if (loop)
		{
			eloop = str+1;
			str = loop;
		}
		else
			return str+1;
	}
}

out(c)
{
	putchar(c);
}

outs(s)
char	*s;
{
	while (*s != '\0')
		out(*s++);
}

outn(i)
{
	char	buf[12], *bp = buf+12;

	*--bp = '\0';
	do	*--bp = i%10+'0', i /= 10; while (i);
	outs(bp);
}
