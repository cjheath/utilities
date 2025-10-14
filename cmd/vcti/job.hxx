#define		LINESIZE	256		/* Line buffer size */

enum	JobOutputState
{
	JOSFailed,			// Failed to start
	JOSOpen,			// Ready for any output
	JOSLeadin,			// Seen leadin char
	JOSSeenr			// Seen 2nd byte of cursor mvmt string
};

class	Job
{
private:
	static	Job*	first;		// First job
	Job*		next;		// next job
	int		fd;		// pty file descriptor
	pid_t		pid;		// Processid of job
	JobOutputState	state;		// Emulator output state
	char		pty[DIRSIZ];	// Pty name
	char		cmd[LINESIZE];	// Command that started job
	MgdWin		*w;		// Window for output

	static	int	select_mask[2];
	static	Job*	current;	// Current job
	static	Job*	previous;	// previous job

	void		Input(Event* ep);
	void		Output();
	void		Output(char c);
	static	void	Funeral(int);	// Called in SIGCLD
	static	void	Genocide();

public:
			Job(char* cmd = 0); // Make new job
			~Job();		// Destroy job
	static	void	Run();		// run the jobs
};

