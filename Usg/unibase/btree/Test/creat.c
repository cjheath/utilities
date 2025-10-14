#include "btest.h"

main(argc, argv)
char	**argv;
{
	char	*name = "btree";

	if (argc > 1)
		name = argv[1];

	bt_close(bt_creat(name,0));
}
