#include	<stdio.h>
#include	<stdlib.h>

int main()
{
	register c;

	while ((c = getchar()) != EOF)
		putchar(c&0x7F);
	exit(0);
}
