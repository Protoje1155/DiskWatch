# include "disk_watch.h"

void exit_error(t_data *data, char *msg, bool free)
{
	char buf[256];
	if (msg != NULL)
	{
		snprintf(buf, sizeof(buf), "disk_watch: %s", msg);
		fprintf(stderr, "%s.\n", buf);
	}
	if (free)
		free_data(data);
	exit(EXIT_FAILURE);
}

void exit_error_perror(t_data *data, char *msg, bool free)
{
	char buf[256];
	snprintf(buf, sizeof(buf), "disk_watch: %s", msg);
	perror(buf);
	if (free)
		free_data(data);
	exit(EXIT_FAILURE);
}

void exit_success(t_data *data, bool free)
{
	if (free)
		free_data(data);
	exit(EXIT_SUCCESS);
}

void free_data(t_data *data)
{
	t_node *curr = data->head;

	if (data->fan_fd >= 0)
		close(data->fan_fd);

	while (curr != NULL)
	{
		t_node *tmp = curr;
		curr = curr->next;
		free(tmp->path);
		free(tmp);
	}
}