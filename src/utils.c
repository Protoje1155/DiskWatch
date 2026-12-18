# include "disk_watch.h"

bool points_to_path(char *symlink_path, char *path)
{
	size_t len = strlen(path);
	while (len > 1 && path[len - 1] == '/')
		len--;
	if (!strncmp(symlink_path, path, len) && (symlink_path[len] == '/' || symlink_path[len] == '\0'))
		return true;
	return false;
}

bool is_one_sec_elapsed(struct timeval start, struct timeval *now)
{
	gettimeofday(now, NULL);
	double elapsed = (now->tv_sec - start.tv_sec) + (now->tv_usec - start.tv_usec)/1e6;
	if (elapsed >= 1.0)
		return true;
	return false;
}

bool set_non_block_fd(int fd)
{
	int flags = fcntl(fd, F_GETFL, 0);
	if (flags == -1)
		return false;

	flags |= O_NONBLOCK;
	if (fcntl(fd, F_SETFL, flags) == -1)
		return false;
	return true;
}

bool mark_directory_recursive(int fan_fd, const char *path)
{
	struct dirent *entry;
	DIR *dir = opendir(path);
	if (!dir)
	{
		if (fanotify_mark(fan_fd, FAN_MARK_ADD, FAN_ACCESS | FAN_CLOSE_WRITE | FAN_EVENT_ON_CHILD, AT_FDCWD, path) == -1)
			return false;
		return true;
	}
	if (fanotify_mark(fan_fd,
						FAN_MARK_ADD,
						FAN_ACCESS | FAN_CLOSE_WRITE | FAN_EVENT_ON_CHILD,
						AT_FDCWD,
						path) == -1)
	{
		closedir(dir);
		return false;
	}

	while ((entry = readdir(dir)) != NULL)
	{
		if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
			continue;

		if (entry->d_type == DT_DIR)
		{
			char subpath[PATH_MAX];
			snprintf(subpath, sizeof(subpath), "%s/%s", path, entry->d_name);
			mark_directory_recursive(fan_fd, subpath);
		}
	}
	closedir(dir);
	return true;
}

bool resolve_fanotify_path(int fd, char *out, size_t out_size)
{
	char fd_path[64];
	ssize_t len;

	snprintf(fd_path, sizeof(fd_path), "/proc/self/fd/%d", fd);

	len = readlink(fd_path, out, out_size - 1);
	if (len == -1)
		return false;

	out[len] = '\0';
	return true;
}

// Fallback: read short process name from /proc/<pid>/comm
bool resolve_fanotify_command_fallback(pid_t pid, char *out, size_t out_size)
{
	char path[64];
	ssize_t n;
	int fd;

	snprintf(path, sizeof(path), "/proc/%d/comm", pid);
	fd = open(path, O_RDONLY | O_CLOEXEC);
	if (fd == -1)
		return false;
	n = read(fd, out, out_size - 1);
	close(fd);
	if (n <= 0)
		return false;
	out[n] = '\0';
	out[strcspn(out, "\n")] = '\0';
	return true;
}

bool resolve_fanotify_command(pid_t pid, char *out, size_t out_size)
{
	char cmd_path[64];
	int fd;
	ssize_t n;

	snprintf(cmd_path, sizeof(cmd_path), "/proc/%d/cmdline", pid);
	fd = open(cmd_path, O_RDONLY | O_CLOEXEC);
	if (fd == -1)
		return resolve_fanotify_command_fallback(pid, out, out_size);
	n = read(fd, out, out_size - 1);
	close(fd);
	if (n <= 0)
		return resolve_fanotify_command_fallback(pid, out, out_size);
	out[n] = '\0';

	/* /proc/<pid>/cmdline is NUL-separated argv[] */
	for (ssize_t i = 0; i < n - 1; i++)
	{
		if (out[i] == '\0')
			out[i] = ' ';
	}
	return true;
}