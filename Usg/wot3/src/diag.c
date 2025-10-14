#include	<curses.h>

char *getenv();

diag(s,a,b,c,d,e,f)
char	*s;
{
	static	nodeb = 0;
	static	char	*env = 0;
	static	looked = 0;
	static	short i;
	static	short j;
	static	char	buf[81];
	register y,x;

	if (!looked) {
		env = getenv("DEBUG");
		nodeb = strcmp(env,"OFF") == 0;
		looked = 1;
	}
	if (nodeb)
		return;
	getyx(stdscr,y,x);
	sprintf(buf,s,a,b,c,d,e,f);
	mvaddnstr(19,0,buf,80);
	refresh();
	for (j = 1; j; j--)
		for (i = 1; i; i++);
	move(y,x);
}
