/*
 *	wot data file copy.
 */
#include	"../src/wot.h"
VFILE	*datav;
BTREE	*b;
char	*dbname;

main(argc, argv)
char	**argv;
{
	b = datav = 0;
	when {
	noexception:
		init();
		copy();
		exit(0);
	others:
		finish();
		raise(AGAIN);	/* Give the message, after cleaning up */
	} endwhen;
}

init()
{
	register char *p, *def;
	register i;

	db_init();

	p = getenv("WOT");
	if (p == 0)
		p = "phone";
	dbname = p;

	def = mkfname(p,"",".def");
	if ((i = open(def,RWMODE)) < 0)
		raise(class(ERRNO,errno),def);
	close(i);
	free(def);

	opendb(p);
#ifndef LOCKING
	vl_lock(datav);
	bt_lock(b);
#endif
}

finish()
{
	if (b)
		bt_close(b);
	if (datav)
		vl_close(datav);
}
