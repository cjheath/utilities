/*
 *	Definitions for variable length record files
 */
#define VFILE	int

VFILE		*vl_open(), *vl_creat();
link		vl_addrec();
unsigned	vl_read();
