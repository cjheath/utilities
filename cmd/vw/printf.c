/*
 *	Mini printf without stdio.
 */
#include	<varargs.h>

#define	flush()	((bp > buf ? write(1, buf, bp-buf) : 0), bp = buf)
#define	putc(c)	((*bp++ = (c)), (bp >= buf+sizeof(buf) ? flush(): 0))

extern	int	errno, sys_nerr;
extern	char	*sys_errlist[];

printf(control, va_alist)
char	*control;
va_dcl
{
	char		buf[512];
	register char	*bp = buf;
	char		nb[12];
	char		sign;
	register char	*cp;
	register	i;		/* Integer conversion */
	register	e = errno;
	int		rightpad;
	char		pad;
	int		size;
	va_list		arg;

	va_start(arg);

	while (*control)
	{
		if (*control++ != '%')
		{
			putc(control[-1]);
			continue;
		}

		rightpad = 0;
		if (*control == '-')
		{
			rightpad = 1;
			control++;
		}

		pad = ' ';
		if (*control == '0')
			pad = *control++;

		for (size = 0; *control >= '0' && *control <= '9'; control++)
			size = size*10 + *control-'0';

		switch (*control++)
		{
		default:
		case '%':
			putc(control[-1]);
			break;

		case 'c':
			i = va_arg(arg, char);
			putc(i);
			break;

		case '!':			/* Put out errno string */
			if (e > 0 && e <= sys_nerr)
			{
				cp = sys_errlist[e];
				goto string;
			}
			cp = "errno ";
			while (*cp)
				putc(*cp++);
			i = e;
			goto integer;

		case 'd':
			i = va_arg(arg, int);
		integer:
			cp = nb+sizeof(nb);
			sign = 0;
			if (i < 0)
			{
				sign = '-';
				i = -i;
			}
			*--cp = '\0';
			do *--cp = i%10+'0'; while (i /= 10);
			if (sign)
				*--cp = sign;
			goto string;

		case 's':
			cp = va_arg(arg, char *);
		string:
			if (cp == 0)
				cp = "<null pointer>";
			if (size)
				i = size-strlen(cp);
			if (size && !rightpad)
				while (i-- > 0)
					putc(pad);
			while (*cp)
				putc(*cp++);
			if (size && rightpad)
				while (i-- > 0)
					putc(pad);
			break;
		}
	}

	flush();
	va_end(arg);
}
