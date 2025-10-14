/*
 *	Look up postcodes database.
 *
 *	Author: Clifford Heath, 1983.
 *	This program is hereby released into the public domain.
 */
#define	EXTERN	
#include	"pc.h"

char    data[80];
struct nameindex
{
	char    k[10];
	short   o;
}
	*b, *nameindex;
long    lseek();

main(argc, argv)
char    **argv;
{
	int		pc;
	long		addr, next;
	register int	nnamei;		/* Number of name index entries. */

	if (argc < 2)
	{
	usage:	printf("Usage: %s [ NNNN | placename ]\n", argv[0]);
		exit(1);
	}

	/*
	 *	Open the postcode data file.
	 */
	pcsetname();
	if ((fd = open(PCFILE, 0)) < 0)
	{
		perror(PCFILE);
		exit(1);
	}

	if (argv[1][0] >= '0' && argv[1][0] <= '9')
	{
		/*
		 *	Look up placenames having specified postcode.
		 */
		if ((pc = atoi(argv[1])) < 1000 || pc > 9999)
			goto usage;

		if ((fi = open(PCINDEX, 0)) < 0)
		{
			perror(PCINDEX);
			exit(1);
		}

		/*
		 *	Ok, read 'em off.
		 */
		for (addr = pclist(pc); addr != 0x7FFFF; addr = next & 0x7FFFF)
		{
			next = pcget(addr, data);
			printf("%s\n", data);
		}
	}
	else
	{
		/*
		 *	Read entire name index into memory.
		 */
		if ((fi = open(PCNAMEI, 0)) < 0)
		{
	bad: 		perror(PCNAMEI);
			exit(1);
		}
		nnamei = lseek(fi, 0L, 2);
		lseek(fi, 0L, 0);
		nameindex = (struct nameindex *)malloc(nnamei);
		if (nameindex == 0)
			goto bad;
		if (read(fi, nameindex, nnamei) != nnamei)
			goto bad;
		nnamei /= sizeof(struct nameindex);

		/*
		 *	Search the name index for first entry matching argv[1].
		 */
		for (b = nameindex; b < nameindex+nnamei; b++)
			if (strancmp(b->k, argv[1], 10) >= 0)
				break;
		if (b > nameindex)
			b--;	/* Use previous entry, some might match */
		addr = (long) (b-nameindex)*512 + b->o;

		/*
		 *	Starting from address 'addr' search file for placename
		 */
		from(addr, argv[1]);
	}
	exit(0);
}

/*
 *	Read off matching entries starting from the one at address 'addr'.
 *	('addr' is the first in a block, and may not match.)
 *	"matching" means that 'arg' is a prefix of the placename.
 *
 *	I/O is grotty; because entries may overlap 512 byte blocks,
 *	we read overlapping 1024 byte blocks. Yuk!
 */
from(addr, arg)
long    addr;
char    *arg;
{
	register char   *e, *p, *q;
	char    buf[1024];
	char    c;
	int     s, eof = 0;

	while (1)
	{
		if (eof)
			break;
		lseek(fd, addr, 0L);
		e = buf+read(fd, buf, 1024);
		if (e < buf)
		{
			perror(PCFILE);
			return;
		}
		else if (e == buf)
			return;
		else if (e != buf+1024)
			eof++;

		/*
		 *	Unpack entries from this block.
		 */
		for (q = 0, p = buf; p < e;)
		{
			p += sizeof(long);
			q = p;
			while (p < e && (*p & 0x80) == 0)
				p++;
			if (p >= e)/* End of buffer */
				break;
			*p &= 0x7F;
			c = *++p;
			*p = '\0';
			s = strancmp(arg, q, strlen(arg));
			if (s < 0)
				return;	/* No more matching entries. */

			if (s == 0)
				printf("%d\t%s\n", pcode(q-sizeof(long)), q);
			*p = c;
		}
		if (q == 0)
			return;
		addr += q-buf-sizeof(long);
	}
}

/*
 *	Unpack bytes out of s into a long, then extract postcode bits.
 */
pcode(s)
char    *s;
{
	register        i;
	long    l;
	char    *lp;

	lp = (char *) &l;
	for (i = 0; i < sizeof(long); i++)
		*lp++ = *s++;
	return (int) ((l >> 19) & 0x1FFF);
}

/*
 *	Case independant fixed-length string comparison.
 */
strancmp(a, b, l)
char    *a, *b;
{
	while (--l && ucase(*a) == ucase(*b))
		*a++, *b++;
	return ucase(*a)-ucase(*b);
}

/*
 *	Uppercase conversion.
 */
ucase(c)
{
	if (c >= 'a' && c <= 'z')
		c -= 'a'-'A';
	return c;
}
