/*
 *	Multifile tail -f
 */
#include	<signal.h>
#include	<setjmp.h>
#include	<errno.h>

#define	NF	60
#define	SIZE	256

int	nf;			/* Number of files */
char	*names[NF];		/* File names */
char	lines[NF][SIZE];	/* Partial lines of files */
char	amount[NF];		/* Size of partial lines */
int	fds[NF];		/* File descriptors of files */
jmp_buf	jb;
long	sigblock();


main(argc, argv)
char	**argv;
{
	register i, r;
	register total;
	register char	*cp, *ep, *mp;
	int	add = 0;
	long	mask;

	argc--, argv++;

	errno = 0;
	while (argc > 0 && nf < NF && errno != EMFILE && errno != ENFILE)
	{
		if (strcmp(*argv, "+") == 0)
			add = 1;
		else if (strcmp(*argv, "-") == 0)
		{
			names[nf] = "-";
			fds[nf++] = 0;
		}
		else if ((fds[nf] = open(*argv, 0)) < 0)
			perror(*argv);
		else
		{
			names[nf] = *argv;
			if (add)
				lseek(fds[nf], 0L, 2);
			nf++;
		}
		argc--, argv++;
	}
	if (nf == 0)
		exit(1);

	/*
	 *	Block alarm signals until the sigpause below ...
	mask = sigblock(01 << (SIGALRM-1));
	 */

	for (;;)
	{
		total = 0;
		for (i = 0; i < nf; i++)
		{
			r = read(fds[i], cp=lines[i]+amount[i], SIZE-amount[i]);

			if (r <= 0)
				continue;	/* Nothing more */
			total += r;
			amount[i] += r;
			ep = cp+r;
			while (cp < ep)
			{
				if (*cp++ == '\n')
				{
					line(i, lines[i], cp-lines[i]);
					for (mp = lines[i]; cp < ep; *mp++ = *cp++)
						;
					ep = mp;
					cp = lines[i];
					amount[i] = ep-cp;
				}
				else if (cp[-1] < ' ')
					cp[-1] = ' ';
			}
			if (ep == lines[i]+SIZE)
			{
				line(i, lines[i], SIZE);
				amount[i] = 0;
			}
		}

		if (total)
			continue;

		/*
		sigpause(mask);
		*/
		sleep(1);
	}
}

line(num, buf, len)
char	*buf;
{
	printf("%s: %.*s", names[num], len, buf);
}
