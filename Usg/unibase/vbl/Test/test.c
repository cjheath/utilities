#include	"../vbl.h"
#include	<signal.h>

#define CLICK	16

#define RSIZ	60
#define NREC	40
#define	WAIT	if (slow) getchar()

var	data[RSIZ*2];
VFILE	*v;

interrupt()
{
	vl_close(v);
	exit(0);
}

main()
{
	register i;
	link	l;
	long	used,total;
	int	slow;

#ifdef	SLOW
	slow = 1;
#else
	slow = 0;
#endif
	when {
	noexception:
		db_init();
		printf("Test loaded\n");
		v = vl_creat("testfile",CLICK);
		signal(SIGINT,interrupt);
		printf("File created OK\n");
		WAIT;

		for (i = 0; i < RSIZ; i++)
			data[i] = (i*221);	/* Randomize data */

		for (i = 0; i < NREC; i++)	/* Add records */
			vl_addrec(v,data,RSIZ);
		printf("\nrecords added\n");
		WAIT;

		for (l = 1L; l <= NREC; l++) {	/* Read data back */
			unsigned r;
			r = vl_read(v,l,data,RSIZ);
			if (r != RSIZ)
			      printf("Record %D read but size is %u\n",l,r);
			for (i = 0; i < RSIZ; i++)
				if (data[i] != (char)(i*221))
					goto baddata;
			continue;
	baddata:	printf("Record %D read but data is wrong at %d\n",l,i);
		}
		printf("All records read\n");
		WAIT;

		for (i = 0; i < RSIZ; i++)
			data[i] = (i*191);	/* Randomize data */

		/* Rewrite records, different size */
		for (l = 1L; l <= NREC; l++)
			vl_write(v,l,data,RSIZ*2);
		printf("\nRecords rewritten\n");
		WAIT;

		vl_use(v,&used,&total); 	/* Get file usage figures */
		printf("Used %D, Total %D\n",used,total);
		WAIT;

		for (l = 1L; l <= NREC; l++)	/* Delete all records */
			vl_trunc(v,l);
		printf("Records truncated\n");
		WAIT;

#ifndef VL_REUSE
		for (l = NREC; l > NREC-3; l--) {
			vl_write(v,l,"xxxxxx",6);
			printf("Wrote deleted record %D\n",l);
		}
#endif
		vl_close(v);
		break;

	exception E_BADARG:
		printf("bad arg\n");
		vl_close(v);
	default:
		raise(AGAIN);
	} endwhen;

	exit(0);
}
