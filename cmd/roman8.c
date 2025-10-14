char	*name[] =
{
	"NUL",
	"SOH",
	"STX",
	"ETX",
	"EOT",
	"ENQ",
	"ACK",
	"BEL",
	"BS",
	"TAB",
	"LF",
	"VT",
	"FF",
	"CR",
	"SO",
	"SI",
	"DLE",
	"XON",
	"DC2",
	"XOF",
	"DC4",
	"NAK",
	"SYN",
	"ETB",
	"CAN",
	"EM",
	"SUB",
	"ESC",
	"FS",
	"GS",
	"RS",
	"US",
	"SP"
};

main(argc, argv)
{
	int	i, j;

	/* Overline heading line */
	under();
	printf("\n");

	blank();

	under();

	/* Print heading line */
	printf("|HEX|");
	for (i = 0; i < 16; i++)
		printf(" %X |", i);
	printf("\n");

	/* Print data lines */
	for (i = 0; i < 256; i += 16)
	{
		if (argc > 1 && i == 128)
		{
			blank();
			under();
			/* Print heading line again */
			printf("|HEX|");
			for (j = 0; j < 16; j++)
				printf(" %X |", j);
			printf("\n");
		}

		blank();

		/* Character or name */
		printf("|   |");
		for (j = i; j < i+16; j++)
		{
			if ((j&0x7F) <= ' ')
				printf("%3s|", name[j&0x7F]);
			else
				printf(" %c |", j);
		}

		/* Octal representation */
		printf("\n|%02X |", i);
		for (j = i; j < i+16; j++)
			printf("%3o|", j);
		printf("\n");

		under();

		/* Decimal representation */
		printf("|   |");
		for (j = i; j < i+16; j++)
			printf("%3d|", j);
		printf("\n");
	}
	exit(0);
}

blank()
{
	register i;

	/* Print blank line */
	printf("|   |");
	for (i = 0; i < 16; i++)
		printf("   |");
	printf("\r\33=");
}

under()
{
	register i;

	/* Underline line */
	printf("_____");
	for (i = 0; i < 16; i++)
		printf("____");
	printf("\r");
}
