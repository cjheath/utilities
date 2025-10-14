/*
 *	Semaphore macros.
 */
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>

#define	sem_create(semid, semp, key, mode)				    \
	(								    \
		((semid) = semget((key), 1, IPC_CREAT|(mode))) != -1	    \
		?							    \
			semctl(semid, 0, SETVAL, 1),			    \
			((semp)->sem_num = 0,				    \
			(semp)->sem_flg = SEM_UNDO),			    \
			semid						    \
		: -1							    \
	)

#define	sem_raise(semid, semp)	((semp)->sem_op = -1, semop(semid, semp, 1))
#define	sem_lower(semid, semp)	((semp)->sem_op = 1, semop(semid, semp, 1))

#define	sem_delete(semid)	semctl(semid, 0, IPC_RMID)

#ifdef	TEST

#define SEMKEY		(key_t)0xfeedface

struct	sembuf	sem;

main(argc, argv)
int	argc;
char	**argv;
{
	/* Semaphore variables */
	register	semid;		/* id of the semaphore */

	/* Get a semaphore */
	if (sem_create(semid, &sem, SEMKEY, 0600) == -1)
	{
		perror("Create failed");
		exit(1);
	}
	printf("created\n");

	if (sem_raise(semid, &sem) == -1)
	{
		perror("Raise failed");
		exit(1);
	}
	printf("raised\n");

	if (sem_lower(semid, &sem) == -1)
	{
		perror("Lower failed");
		exit(1);
	}
	printf("lowered\n");

	if (sem_delete(semid) == -1)
	{
		perror("Delete failed");
		exit(1);
	}
	printf("deleted\n");

	exit(0);
}
#endif
