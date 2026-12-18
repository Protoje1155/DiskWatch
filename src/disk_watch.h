# pragma once
#define _GNU_SOURCE
# include <stdio.h>
# include <stdbool.h>
# include <string.h>
# include <stdlib.h>
# include <sys/stat.h>
# include <unistd.h>
# include <fcntl.h>
# include <libgen.h>
# include <signal.h>
# include <dirent.h>
#include <sys/fanotify.h>
#include <sys/time.h>
# include <errno.h>
#include <math.h>

# define DEFAULT_MONITORING_PATH "/home"
# define DEFAULT_LOG_OUTPUT "/var/log/disk_watch/disk_watch.log"
# define SAMPLE_SIZE 5000

# define FILES_READ_THRESHOLD 15
# define ENTROPY_THRESHOLD 7.5

extern int g_run;

typedef struct s_node
{
	char *path;
	int files_rps;	// read per sec
	char last_cmd[PATH_MAX];
	char last_path[PATH_MAX];
	pid_t last_pid;

	struct s_node *next;
} t_node;

typedef struct s_data
{
	t_node *head;
	int fan_fd;
	bool debug;
} t_data;

// valid_paths.c
bool	check_paths(int argc, char **argv);

// exit.c
void	exit_success(t_data *data, bool free);
void	exit_error_perror(t_data *data, char *msg, bool free);
void	exit_error(t_data *data, char *msg, bool free);
void	free_data(t_data *data);

//daemon.c
void	daemonize(t_data *data);
void	monitoring(t_data *data);

// fanotify.c
void	setup_fanotify(t_data *data);
void	process_fanotify_events(t_data *data);

//utils.c
bool	points_to_path(char *symlink_path, char *path);
bool	is_one_sec_elapsed(struct timeval start, struct timeval *now);
bool	set_non_block_fd(int fd);
bool	mark_directory_recursive(int fan_fd, const char *path);
bool	resolve_fanotify_path(int fd, char *out, size_t out_size);
bool	resolve_fanotify_command(pid_t pid, char *out, size_t out_size);

//entropy_calc.c
void	handle_entropy(t_data *data, char *symlink_path, t_node *p);