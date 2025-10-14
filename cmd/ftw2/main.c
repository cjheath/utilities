fn(name, sp, flag)
char	*name;
struct	stat	*sp;
int	flag;
{
	printf("%s\n", name);
	return 0;
}

main(argc, argv)
char	**argv;
{
	while (--argc > 0)
		ftw(*++argv, fn, 57);
}
