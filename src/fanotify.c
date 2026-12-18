# include "disk_watch.h"

void setup_fanotify(t_data *data)
{
	t_node *curr = data->head;
	data->fan_fd = fanotify_init(FAN_CLASS_NOTIF | FAN_CLOEXEC, O_RDONLY | O_LARGEFILE);
	if (data->fan_fd == -1)
		exit_error_perror(data, "fanotify_init", true);
	if (!set_non_block_fd(data->fan_fd))
		exit_error_perror(data, "fcntl", true);
	if (data->debug)
		printf("[DEBUG] fanotify initialized (fd=%d)\n", data->fan_fd);

	while (curr != NULL)
	{
		if (!mark_directory_recursive(data->fan_fd, curr->path))
			exit_error_perror(data, "fanotify_mark", true);
		if (data->debug)
			printf("[DEBUG] Recursively marked directory with fanotify: %s\n", curr->path);
		curr = curr->next;
	}
}

static void handle_fanotify_event(t_data *data, struct fanotify_event_metadata *meta)
{
	struct stat st;
	char symlink_path[PATH_MAX];
	char cmd[PATH_MAX];

	// only monitor regular files
	if (fstat(meta->fd, &st) == -1 || !S_ISREG(st.st_mode))
		return;

	if (meta->pid == getpid())
    	return;

	if (!resolve_fanotify_path(meta->fd, symlink_path, sizeof(symlink_path)))
		return;
	if (!resolve_fanotify_command(meta->pid, cmd, sizeof(cmd)))
		strcpy(cmd, "Unkown Command");
	if (data->debug)
		printf("[DEBUG] Fanotify event: path='%s', pid=%d, cmd='%s'\n", symlink_path, meta->pid, cmd);

	for (t_node *p = data->head; p; p = p->next)
	{
		if (points_to_path(symlink_path, p->path))
		{
			strcpy(p->last_cmd, cmd);
			strcpy(p->last_path, symlink_path);
			p->last_pid = meta->pid;
			if (meta->mask & FAN_ACCESS)
				p->files_rps++;
			if (meta->mask & FAN_CLOSE_WRITE)
				handle_entropy(data, symlink_path, p);
		}
	}
}

void process_fanotify_events(t_data *data)
{
	char buffer[4096];
	ssize_t bytes_read;

	bytes_read = read(data->fan_fd, buffer, sizeof(buffer));
	if (bytes_read > 0)
	{
		struct fanotify_event_metadata *meta;
		for (meta = (struct fanotify_event_metadata *)buffer;
				FAN_EVENT_OK(meta, bytes_read);
				meta = FAN_EVENT_NEXT(meta, bytes_read))
		{
			handle_fanotify_event(data, meta);
			close(meta->fd);
		}
	}
}