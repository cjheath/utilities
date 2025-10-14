/*
 *	Execute a command for each line of standard input
 *	using arguments read from  the line.
 */
#include	<stdio.h>

#define	BUFSIZE 2048
#define	TRIES	5
#define	SLEEP	2

char	buf[BUFSIZE];		/* Argv data */
char	*words[BUFSIZE];	/* Argv list */
int	tries;			/* Count of times fork attempted */
int	pid;			/* Child process id */
int	status;			/* Child termination status */
int	succeed;		/* Number that succeeded */
int	fail;			/* Number that failed */
int	sig;			/* Number that were killed */

main(argc,argv)
char	**argv;
{
	register space;
	register char	*cp;
	register char	**pp;
	register char	**wp;

	argc--; argv++;
	if (argc <= 0) {
		fprintf(stderr,"Usage: %s command <list\n", argv[-1]);
		exit(0);
	}
	pp = words;
	while (argc--)
		*pp++ = *argv++;
	while (fgets(buf, BUFSIZE, stdin) != NULL) {
		/*
		 *	Parse words from command line
		 */
		space = 1;
		for (cp = buf, wp = pp; *cp != '\n' && *cp != '\0'; cp++) {
			if (*cp == ' ' || *cp == '\t') {
				*cp = '\0';
				space = 1;
				continue;
			}
			if (space) {
				*wp++ = cp;
				space = 0;
			}
		}
		*cp = '\0';
		*wp = (char *)NULL;
		/*
		 *	Now execute the command
		 */
		tries = 0;
	again:
		switch (pid = fork()) {
		case -1:
			perror("Fork failed");
			if (++tries >= TRIES) {
				fprintf(stderr,"Gave up\n");
				exit(1);
			}
			sleep(SLEEP);
			goto again;

		case 0:		/* Child process */
			execvp(words[0], words);
			perror(words[0]);
			exit(1);

		default: 	/* Parent process */
			while (pid != wait(&status))
				if ((status & 0xFF) == 0xFF)
					break;	/* Child stopped */
			if (status & 0xFF00)	/* Exit status */
				fail++;
			else
				if (status & 0xFF)	/* Signal killed it? */
					sig++;
				else
					succeed++;
			if (succeed == 0 && fail > TRIES)
			{
				fprintf(stderr,"Gave up\n");
				exit(1);
			}
			break;
		}
	}
	if (succeed && fail)
		fprintf(stderr,"%d succeeded\n%d failed\n",
			succeed, fail);
	if (sig)
		fprintf(stderr,"%d killed\n", sig);
	if (fail)
		exit(1);
	exit(0);
}
