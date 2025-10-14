#include	<stdlib.h>
#include	<unistd.h>

long long	foo(void);

long long
foo(void)
{
	long long	two32 = 65536;
	long long	big = 12345678;
	char	*foo_1;
	char	*foo_2;

	two32 = two32*two32;
	big = big*two32+big;

	foo_1 = (char*) malloc(100);
	foo_2 = (char*) malloc(1024);

	free(foo_1);

	sleep(1);

	return big;
}

void 
bar(char *p)
{
	free(p);
}

int rec3(int d);

void
rec2(int depth)
{
	if (depth == 0)
		return;

	malloc(1024);
	sleep(1);
	rec3(depth - 1);
}

rec3(int d)
{
	rec2(d);
}

void
rec(int depth)
{
	if (depth == 0)
		return;

	malloc(1024);
	sleep(1);
	rec(depth - 1);
}


void
main(int argc, char**argv)
{
	int	i;
	char	*main_1;

	for (i = 0; i < 4; i++)
		foo();

	main_1 = (char*) malloc(512);

	bar(main_1);

	rec(5);
	rec2(5);

	exit(EXIT_SUCCESS);
}
