/*
 *	Count bits.
 */
#include	<stdio.h>

char	bpc[256];
long	bits, max;

main()
{
	register i, c, m, n;

	for (c = 0; c < 256; c++)
	{
		for (n = 0, m = 01; m <= 0x80; m <<= 1)
			if (c&m)
				n++;
		bpc[c] = n;
	}

	while ((c = getchar()) != EOF)
	{
		max += 8;
		bits += bpc[c&0xFF];
	}
	printf("%ld/%ld\n", bits, max);
}
