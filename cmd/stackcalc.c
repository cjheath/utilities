/*
 *	Screen calculator.
 *	32 bit ints only.
 *	Sorry about the lack of doco:
 *	... read the switch cases in main for commands.
 *
 *	Author: Clifford Heath, Hewlett Packard Australian Software Operation.
 *		(uucp, mail: [hpfcla!]hpausla!cjh, ACSnet: cjh@hpausla.oz)
 */

#include	<stdio.h>
#include	<setjmp.h>
#include	<termio.h>
#include	<signal.h>
#define	reg	register

typedef	struct
{
	long	v;
}
	Val;

Val	zero = { 0 };
Val	stack[20];
int	sp = 0;
Val	getnum(), pop();
int	peekc;
int	base = 10;
jmp_buf	jb;
char	*strchr();
int	entered = 1;

main()
{
	Val	v;
	int	c;
	int	cexit();

	setbuf(stdout, NULL);
	signal(SIGINT, cexit);

	init();
	sp = 0;

	for (;;)
	{
		if (setjmp(jb))
		{			/* Reset after an error */
			entered = 1;
			peekc = 0;	/* Flush the char */
		}

		if (!sp)
			push(zero, 1);

		c = kb();

		/*
		 *	Is it a number ?
		 */
		if (c == '_'
		 || (dconv(c) != -1 && dconv(c) < base))
		{
			peekc = c;
			if (entered)
				(void) pop();
			push(zero, 1);
			stack[0] = getnum();
			showall();
			entered = 0;
			continue;
		}

		switch (c)
		{
		case '\004':
			cexit(0);
			break;

		default:
			bell();
			break;

		case '\r': case '\n':
			push(stack[0], 1);
			entered = 1;
			break;

		case 'C':		/* Clear whole stack */
			while (sp)
				(void) pop();
			push(zero, 1);
			entered = 1;
			break;

		case 'Z':		/* Pop stack */
			(void) pop();
			/* push(zero, 1); */
			break;

		case 'B':
			base = 2;
			showall();
			break;

		case 'O':
			base = 8;
			showall();
			break;

		case 'X':
			base = 16;
			showall();
			break;

		case 'D':
			base = 10;
			showall();
			break;

		case ',':
			v = pop();
			if (v.v >= 2 && v.v <= 36)
			{
				base = v.v;
				showall();
			}
			else
				bell();
			break;

		case '!':	/* Factorial */
		case '~':	/* Complement */
		case '`':	/* Change sign */
			unop(c);
			entered = 0;
			break;

		case '&':	/* And */
		case '|':	/* Or */
		case '^':	/* Exor */

		case '+':	/* Plus */
		case '-':	/* Minus */
		case '*':	/* Multiply */
		case '/':	/* Divide */
		case '%':	/* Modulus */

		case '@':	/* Exponentiate */
			binop(c);
			entered = 0;
			break;
		}
	}
}

unop(c)
{
	Val	v1, v;

	v1 = pop();

	switch (c)
	{
	case '!':	
			/*
			 *	Protect ourselves from turkeys.
			 */
			v.v = v1.v;
			if (v1.v == 0)
				break;
			if (v1.v > 1000 || v1.v < -1000)
			{
				bell();
				break;
			}

			if (v1.v < 0)
				++v1.v;
			else
				--v1.v;

			while (v1.v)
				if (v1.v < 0)
					v.v *= v1.v++;
				else
					v.v *= v1.v--;
			break;
	case '~':	v.v = ~v1.v; break;
	case '`':	v.v = -v1.v; break;
	}
	push(v, 1);
}

binop(c)
{
	Val	v1, v2, v;

	if (sp < 2)
	{
		bell();
		return;
	}
	v1 = pop();
	v2 = pop();
	switch (c)
	{
	case '&':	v.v = v2.v&v1.v; break;
	case '|':	v.v = v2.v|v1.v; break;
	case '^':	v.v = v2.v^v1.v; break;

	case '+':	v.v = v2.v+v1.v; break;
	case '-':	v.v = v2.v-v1.v; break;
	case '*':	v.v = v2.v*v1.v; break;
	case '/':	v.v = v2.v/v1.v; break;
	case '%':	v.v = v2.v%v1.v; break;

	case '@':	v.v = v2.v;		/* Exponentiate */
			if (v1.v < 1)
			{
				bell();
				break;
			}
			while (--v1.v)
				v.v *= v2.v;
			break;
	}
	push(v, 1);
}

/*
 *	Stack operations.
 */
Val
pop()
{
	reg	i;
	Val	v;

	if (!sp)
	{
		bell();
		/*
		error("Stack empty");
		*/
		longjmp(jb, 1);
	}

	v = stack[0];
	for (i = 1; i < sp; i++)
		stack[i-1] = stack[i];
	sp--;

	if (!delline())
	{
		for (i = 0; i < sp; i++)
		{
			show(stack[i]);
			down(1);
		}
		clreol();
		cu_up(sp);
	}
	return v;
}

showall()
{
	reg	i;

	for (i = 0; i < sp; )
	{
		show(stack[i]);
		if (++i < sp)
			down(1);
	}
	cu_up(sp-1);
}

push(v, sh)
Val	v;
{
	reg	i;

	for (i = sp; i > 0; i--)
		stack[i] = stack[i-1];
	stack[0] = v;
	sp++;

	if (sh)
		showall();
}

/*
 *	Conversions.
 */
show(v)
Val	v;
{
	char	buf[60];
	char	*bp = buf+60;
	long	l = v.v;
	char	sign = '+';

	clreol();

	if (l < 0)
	{
		sign = '-';
		l = -l;
		if (l <= 0)		/* Negative didn't fit in positive */
		{
			sign = '+';
			l = 0;
		}
	}

	*--bp = '\0';
	*--bp = '\r';
	do
	{
		*--bp = "0123456789abcdefghijklmnopqrstuvwxyz"[l%base];
		l /= base;
	} while (l);

	if (sign == '-')
		*--bp = sign;

	putp(bp);
}

Val
getnum()
{
	Val	v;
	int	sign = 1;
	int	d;
	reg	cnt = 0;

	clreol();

	if ((peekc = kb()) == '_')
	{
		putchar('-');
		peekc = 0;
		sign = -1;
	}

	v.v = 0;
	for (;;)
	{
		peekc = kb();
		if (peekc == '\010')
		{
			v.v /= base;
			peekc = 0;
			putchar('\010');
			putchar(' ');
			putchar('\010');
			continue;
		}
		if ((d = dconv(peekc)) < 0)
			break;
		cnt++;
		putchar(peekc);

		v.v = v.v*base + d;
		peekc = 0;
	}
	v.v *= sign;
	putchar('\r');
	if (!cnt)
		longjmp(jb, 1);
	return v;
}

/*
 *	Convert an ascii digit to it's value.
 */
dconv(c)
char	c;
{
	static	char	*digits = "0123456789abcdefghijklmnopqrstuvwxyz";
	char	*p;

	if (p = strchr(digits, c))
		return p - digits;
	return -1;
}
	

/*
 *	This is the output module.
 */

struct	termio	tty, otty;
static	init_fd;
char	*up, *dl, *ce;

cexit(code)
{
	down(sp);
	fflush(stdout);
	ioctl(init_fd, TCSETAW, &otty);
	exit(code);
}

init()
{
	char	tent[1024];		/* tgetent buffer */
	char	*getenv();
	char	*term = getenv("TERM");

	if (!term)
	{
		printf("Sorry, you need to set $TERM\n");
		exit(1);
	}
	if (tgetent(tent, term) < 0)
	{
		printf("Your $TERM isn't in the database!\n");
		exit(1);
	}
	up = tgetstr("up", tent);
	dl = tgetstr("dl", tent);
	ce = tgetstr("ce", tent);
	if (!up)
	{
		printf("You must have up cursor capability\n");
		exit(1);
	}

	if (ioctl(init_fd = 1, TCGETA, &tty) == -1)
		ioctl(init_fd = 2, TCGETA, &tty);
	otty = tty;
	tty.c_iflag &= ~(BRKINT|ICRNL|INLCR|IXOFF);
	tty.c_lflag &= ~(ICANON|ECHO);
	tty.c_oflag &= ~(ONLCR|OCRNL);
	tty.c_cc[VMIN] = tty.c_cc[VTIME] = 1;
	ioctl(init_fd, TCSETAW, &tty);
}

/* Clear line */
clreol()
{
	if (ce)
		putp(ce);
	else
		putp("                                ");
}

/* Cursor down */
down(n)
{
	while (n-- > 0)
		putchar('\n');
}

/* Cursor up */
cu_up(n)
{
	while (n-- > 0)
		putp(up);
}

/* Delete line */
delline()
{
	if (dl)
		putp(dl);
	else
		return 0;
	return 1;
}

/* Ring the bell */
bell()
{
	putchar('\7');
}

/*
 *	Read the keyboard.
 */
kb()
{
	char	c;
	int	s;

	if (peekc)
	{
		s = peekc;
		peekc = 0;
		return s;
	}
	fflush(stdout);
	while (read(0, &c, 1) != 1)
		;
	s = c;
	s &= 0xFF;
	return s;
}
