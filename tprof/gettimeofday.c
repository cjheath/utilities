/*
 * This little program determines what resolution is possible from gettimeofday
 * by returning the smallest non-zero interval between two calls.
 */
#include	<sys/time.h>
#include	<limits.h>
#include	<unistd.h>

main()
{
	register int		i;
	long			min = LONG_MAX;
	long			diff;
	struct	timeval		tv1;
	struct	timeval		tv2;
	struct	timezone	tz;

	tz.tz_dsttime = DST_AUST;
	tz.tz_minuteswest = -10*60;

	gettimeofday(&tv1, &tz);
	for (i = 0; i < 10000; i++)
	{
		gettimeofday(&tv2, &tz);
		if (tv2.tv_sec == tv1.tv_sec)
		{
			diff = tv2.tv_usec - tv1.tv_usec;
			if (diff == 0)
				continue;
			//printf("delta tv_usec = %ld\n", diff);
			if (min > diff)
				min = diff;
		}
		tv1 = tv2;
	}
	printf("Min delta tv_usec = %ld\n", min);
}
