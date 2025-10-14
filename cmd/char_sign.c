#include	<stdio.h>

main()
{
	char	c = 0x80;
	int	i = c;

	if (i < 0)
		printf("Chars sign-extend\n");
	else if (c < 0)
		printf("Chars signed but don't extend\n");
	else
		printf("Chars unsigned\n");
}
