#include	<stdio.h>
#include	"wot.h"

int	line_fld[] = {
	0,		/* Surname */
	1,		/* Othernames */
	1,		/* Title */
	19,		/* Comment 1 */
	20,		/* Comment 2 */
	-1,
	14,		/* Building */
	15,		/* Address */
	16,		/* Suburb */
	18,		/* Postcode */
	17,		/* State */
	2,		/* Phone */
	13,		/* Telex */
	21,		/* Comment 3 */
	-2
};

	/* Additional fields to index, with the mode */
int	index[] = { 1,2, 18,1, 19,2, 20,2, 21,2, -1 };
char	line[100];
char	*dbname;

main(argc,argv)
char	**argv;
{
	register i,n;

	dbname = getenv("WOT");
	if (dbname == 0)
		dbname = "phone";
	db_init();
	opendb(dbname);
	for (i = 0; i < NFIELD; i++)
		f[i].isx = f[i].dfltx;
	for (i = 0; index[i] >= 0; i += 2)
		f[index[i]].isx = index[i+1];
	flock();
	gets(line);
	while (!feof(stdin)) {
		for (i = 0; i < NFIELD; i++)
			f[i].ptr[0] = '\0';
		for (i = 0; (n = line_fld[i]) > -2; i++) {
			if (n >= 0) {
				if (f[n].ptr[0] != '\0')
					strcat(f[n].ptr,", ");
				strncat(f[n].ptr,line,
						f[n].sz - strlen(f[n].ptr));
			}
			if (gets(line) == NULL)
				line[0] = '\0';
		}
		addrecord();
	}
	fulock();
	bt_close(b);
	vl_close(datav);
}
