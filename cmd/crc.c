/*
 *	crc - calculate crc polynomials
 *
 *	Calculate, intelligently, the CRC of a dataset incrementally given a 
 *	buffer full at a time.
 * 
 *	Usage:
 *	 	newcrc = crc( oldcrc, bufadr, buflen )
 *	 		unsigned int oldcrc, buflen;
 *	 		char *bufadr;
 *
 *	Compile with -DUTIL for a program that prints file's CRCs to stdout.
 *	Compile with -DMAKETAB to print values for crctab to stdout
 *
 *	-------------------------------------------
 *	Mark G. Mendel, Network Systems Corporation
 *	ihnp4!umn-cs!hyper!mark
 *	-------------------------------------------
 *	Clifford Heath, Hewlett Packard Australian Software Operation.
 *	(hpfcla!hpausla)
 *		32 bit crc stuff added.
 *		-DUTIL changed to a nice utility.
 */

/*
 *	P is the CRC polynomial.
 *	If you change P or W, you must change crctab[]'s contents
 *	to what is printed by -DMAKETAB
 *
 *	The 16 bit one here is used by XMODEM (almost CCITT).
 *		(Initialize crc to 0 for XMODEM, -1 for CCITT.)
 *	The 32 bit one was for the initial experiment.
 */

/*
#define	P	0x1021
#define W	16		/* number of bits in CRC: 16 or 32 */

#define	P	0x10210421	/* Try this for a first pass */
#define W	32		/* number of bits in CRC: 16 or 32 */

#define B	8		/* Number of bits per char: don't change it. */

#if	W == 32
typedef	unsigned long 	crc_t;
#else
typedef	unsigned short	crc_t;
#endif

static crc_t   crctab[1 << B] =
{				/* as calculated by initcrctab() */
	0x00000000,  0x10210421,  0x20420842,  0x30630c63,
	0x40841084,  0x50a514a5,  0x60c618c6,  0x70e71ce7,
	0x81082108,  0x91292529,  0xa14a294a,  0xb16b2d6b,
	0xc18c318c,  0xd1ad35ad,  0xe1ce39ce,  0xf1ef3def,
	0x12314631,  0x02104210,  0x32734e73,  0x22524a52,
	0x52b556b5,  0x42945294,  0x72f75ef7,  0x62d65ad6,
	0x93396739,  0x83186318,  0xb37b6f7b,  0xa35a6b5a,
	0xd3bd77bd,  0xc39c739c,  0xf3ff7fff,  0xe3de7bde,
	0x24628c62,  0x34438843,  0x04208420,  0x14018001,
	0x64e69ce6,  0x74c798c7,  0x44a494a4,  0x54859085,
	0xa56aad6a,  0xb54ba94b,  0x8528a528,  0x9509a109,
	0xe5eebdee,  0xf5cfb9cf,  0xc5acb5ac,  0xd58db18d,
	0x3653ca53,  0x2672ce72,  0x1611c211,  0x0630c630,
	0x76d7dad7,  0x66f6def6,  0x5695d295,  0x46b4d6b4,
	0xb75beb5b,  0xa77aef7a,  0x9719e319,  0x8738e738,
	0xf7dffbdf,  0xe7fefffe,  0xd79df39d,  0xc7bcf7bc,
	0x48c518c4,  0x58e41ce5,  0x68871086,  0x78a614a7,
	0x08410840,  0x18600c61,  0x28030002,  0x38220423,
	0xc9cd39cc,  0xd9ec3ded,  0xe98f318e,  0xf9ae35af,
	0x89492948,  0x99682d69,  0xa90b210a,  0xb92a252b,
	0x5af45ef5,  0x4ad55ad4,  0x7ab656b7,  0x6a975296,
	0x1a704e71,  0x0a514a50,  0x3a324633,  0x2a134212,
	0xdbfc7ffd,  0xcbdd7bdc,  0xfbbe77bf,  0xeb9f739e,
	0x9b786f79,  0x8b596b58,  0xbb3a673b,  0xab1b631a,
	0x6ca794a6,  0x7c869087,  0x4ce59ce4,  0x5cc498c5,
	0x2c238422,  0x3c028003,  0x0c618c60,  0x1c408841,
	0xedafb5ae,  0xfd8eb18f,  0xcdedbdec,  0xddccb9cd,
	0xad2ba52a,  0xbd0aa10b,  0x8d69ad68,  0x9d48a949,
	0x7e96d297,  0x6eb7d6b6,  0x5ed4dad5,  0x4ef5def4,
	0x3e12c213,  0x2e33c632,  0x1e50ca51,  0x0e71ce70,
	0xff9ef39f,  0xefbff7be,  0xdfdcfbdd,  0xcffdfffc,
	0xbf1ae31b,  0xaf3be73a,  0x9f58eb59,  0x8f79ef78,
	0x918a3188,  0x81ab35a9,  0xb1c839ca,  0xa1e93deb,
	0xd10e210c,  0xc12f252d,  0xf14c294e,  0xe16d2d6f,
	0x10821080,  0x00a314a1,  0x30c018c2,  0x20e11ce3,
	0x50060004,  0x40270425,  0x70440846,  0x60650c67,
	0x83bb77b9,  0x939a7398,  0xa3f97ffb,  0xb3d87bda,
	0xc33f673d,  0xd31e631c,  0xe37d6f7f,  0xf35c6b5e,
	0x02b356b1,  0x12925290,  0x22f15ef3,  0x32d05ad2,
	0x42374635,  0x52164214,  0x62754e77,  0x72544a56,
	0xb5e8bdea,  0xa5c9b9cb,  0x95aab5a8,  0x858bb189,
	0xf56cad6e,  0xe54da94f,  0xd52ea52c,  0xc50fa10d,
	0x34e09ce2,  0x24c198c3,  0x14a294a0,  0x04839081,
	0x74648c66,  0x64458847,  0x54268424,  0x44078005,
	0xa7d9fbdb,  0xb7f8fffa,  0x879bf399,  0x97baf7b8,
	0xe75deb5f,  0xf77cef7e,  0xc71fe31d,  0xd73ee73c,
	0x26d1dad3,  0x36f0def2,  0x0693d291,  0x16b2d6b0,
	0x6655ca57,  0x7674ce76,  0x4617c215,  0x5636c634,
	0xd94f294c,  0xc96e2d6d,  0xf90d210e,  0xe92c252f,
	0x99cb39c8,  0x89ea3de9,  0xb989318a,  0xa9a835ab,
	0x58470844,  0x48660c65,  0x78050006,  0x68240427,
	0x18c318c0,  0x08e21ce1,  0x38811082,  0x28a014a3,
	0xcb7e6f7d,  0xdb5f6b5c,  0xeb3c673f,  0xfb1d631e,
	0x8bfa7ff9,  0x9bdb7bd8,  0xabb877bb,  0xbb99739a,
	0x4a764e75,  0x5a574a54,  0x6a344637,  0x7a154216,
	0x0af25ef1,  0x1ad35ad0,  0x2ab056b3,  0x3a915292,
	0xfd2da52e,  0xed0ca10f,  0xdd6fad6c,  0xcd4ea94d,
	0xbda9b5aa,  0xad88b18b,  0x9debbde8,  0x8dcab9c9,
	0x7c258426,  0x6c048007,  0x5c678c64,  0x4c468845,
	0x3ca194a2,  0x2c809083,  0x1ce39ce0,  0x0cc298c1,
	0xef1ce31f,  0xff3de73e,  0xcf5eeb5d,  0xdf7fef7c,
	0xaf98f39b,  0xbfb9f7ba,  0x8fdafbd9,  0x9ffbfff8,
	0x6e14c217,  0x7e35c636,  0x4e56ca55,  0x5e77ce74,
	0x2e90d293,  0x3eb1d6b2,  0x0ed2dad1,  0x1ef3def0,
};

crc_t
crc(icrc, icp, icnt)
crc_t		icrc;
unsigned char	*icp;
unsigned	icnt;
{
	register crc_t		val = icrc;
	register unsigned char *cp = icp;
	register unsigned int   cnt = icnt;

	if (cnt <= 0)
		return val;
	do
		val = (val << B) ^ crctab[(val >> (W-B)) ^ *cp++];
	while (--cnt > 0);

	return val;
}

#ifdef MAKETAB
main()
{
	register	b, i;
	register crc_t	v;

	for (b = 0; b <= (1 << B)-1; ++b)
	{
		for (v = b << (W-B), i = B; --i >= 0;)
			if (v & (01<<(W-1)))
				v = (v << 1) ^ P;
			else
				v <<= 1;
		crctab[b] = v;

#if	W == 32
		printf("0x%08X,", v);
		if ((b & 3) == 3)
#else
		printf("0x%04X,", v & 0xFFFF);
		if ((b & 7) == 7)
#endif
			printf("\n");
		else
			printf("  ");
	}
}
#endif

#ifdef UTIL

main(argc, argv)
int     argc;
char  **argv;
{
	if (argc > 2)
		while (--argc > 0)
			file_crc(1, *++argv);
	else if (argc == 2)
		file_crc(0, argv[1]);
	else
		file_crc(0, "-");
}

file_crc(prname, name)
char	*name;
{
	int     fd;
	int     nr;
	char    buf[4096];
	crc_t	val;

	if (strcmp(name, "-") == 0)
		fd = 0;
	else if ((fd = open(name, 0)) < 0)
	{
		perror(name);
		return;
	}
	if (prname)
		printf("%s: ", name);

	val = 0;
	while ((nr = read(fd, buf, 4096)) > 0)
		val = crc(val, buf, nr);

	if (nr != 0)
		perror("");

	if (fd)
		close(fd);

#if	W == 32
	printf("%08X\n", val);
#else
	printf("%04X\n", val & 0xFFFF);
#endif
}
#endif
