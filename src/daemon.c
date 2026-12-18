# include "disk_watch.h"

void daemonize(t_data *data)
{
	pid_t pid = fork();

	if (pid < 0)
		exit_error_perror(data, "fork", true);
	if (pid > 0)
		exit_success(data, true);

	// 1. Create a new session, detach from terminal
	if (setsid() < 0)
		exit_error_perror(data, "setsid", true);

	// 2. Reset file creation mask
	umask(0);

	// 3. Close standard file descriptors
	close(STDIN_FILENO);
	close(STDOUT_FILENO);
	close(STDERR_FILENO);

	// 4. redirect stdout/stderr to a log file
	int fd = open(DEFAULT_LOG_OUTPUT, O_WRONLY | O_CREAT | O_APPEND, 0600);
	if (fd >= 0)
	{
		dup2(fd, STDOUT_FILENO);
		dup2(fd, STDERR_FILENO);
		setvbuf(stdout, NULL, _IONBF, 0);
		setvbuf(stderr, NULL, _IONBF, 0);
		close(fd);
	}
	else
		exit_error(data, NULL, true);
}

void evaluate_counters(t_data *data)
{
	for (t_node *p = data->head; p != NULL; p = p->next)
	{
		if (p->files_rps >= FILES_READ_THRESHOLD)
		{
			printf(
				"[WARNING] Disk read abuse detected!\n"
				"         Monitored Path : %s\n"
				"         Files/sec      : %d (threshold %d)\n"
				"         Last PID       : %d\n"
				"         Last File      : %s\n"
				"         Command        : %s\n",
				p->path,
				p->files_rps,
				FILES_READ_THRESHOLD,
				p->last_pid,
				p->last_path,
				p->last_cmd
			);
		}
		p->files_rps = 0;
	}
}

void monitoring(t_data *data)
{
	struct timeval start, now;
	fd_set rfds, master;

	setup_fanotify(data);
	FD_ZERO(&master);
	FD_SET(data->fan_fd, &master);
	gettimeofday(&start, NULL);
	while (g_run)
	{
		struct timeval timeout;
		timeout.tv_sec = 0;
		// 100 milliseconds
		timeout.tv_usec = 100 * 1000;
		rfds = master;
		int ret = select(data->fan_fd + 1, &rfds, NULL, NULL, &timeout);
		if (ret == -1)
		{
			if (errno == EINTR)
				continue;
			exit_error_perror(data, "select", true);
		}
		if (ret > 0 && FD_ISSET(data->fan_fd, &rfds))
			process_fanotify_events(data);
		if (is_one_sec_elapsed(start, &now))
		{
			evaluate_counters(data);
			start = now;
		}
	}
}