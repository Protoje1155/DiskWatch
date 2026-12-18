# include "disk_watch.h"

int g_run = 1;

void parse(t_data *data, int argc, char **argv)
{	
	data->fan_fd = -1;
	data->debug = false; // toggle debug mode on/off

	if (argc == 1)
	{
		data->head = malloc(sizeof(t_node));
		if (!data->head)
			exit_error_perror(data, "malloc", false);
		memset(data->head, 0, sizeof(t_node));
		data->head->path = strdup(DEFAULT_MONITORING_PATH);
		if (!data->head->path)
		{
			free(data->head);
			exit_error_perror(data, "strdup", false);
		}
		return ;
	}

	t_node *prev = NULL;
	for (int i = 1; i < argc; i++)
	{
		t_node *curr = malloc(sizeof(t_node));
		if (!curr)
			exit_error_perror(data, "malloc", true);
		memset(curr, 0, sizeof(t_node));
		curr->path = strdup(argv[i]);
		if (!curr->path)
		{
			free(curr);
			exit_error_perror(data, "strdup", true);
		}

		if (prev == NULL)
			data->head = curr;
		else
			prev->next = curr;
		prev = curr;
	}
}

bool ensure_logfile(char *path)
{
	char tmp[512];
	char *p = NULL;
	size_t len;
	char *path_copy = strdup(path);

	if (!path_copy)
		return false;

	char *dir = dirname(path_copy);
	snprintf(tmp, sizeof(tmp), "%s", dir);
	len = strlen(tmp);
	if (tmp[len - 1] == '/')
		tmp[len - 1] = 0;

	for (p = tmp + 1; *p; p++)
	{
		if (*p == '/')
		{
			*p = 0;
			mkdir(tmp, 0755);
			*p = '/';
		}
	}
	mkdir(tmp, 0755);
	free(path_copy);

	int fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0600);
	if (fd < 0)
	{
		fprintf(stderr, "Cannot open or create logfile '%s'\n", path);
		return false;
	}

	if (write(fd, "", 0) < 0)
	{
		fprintf(stderr, "Cannot write to logfile '%s'\n", path);
		close(fd);
		return false;
	}
	close(fd);
return true;
}

void handle_signal(int sig)
{
	if (sig == SIGTERM)
		g_run = 0;
}

void setup_signal(t_data *data)
{
	struct sigaction sa;
	sa.sa_handler = handle_signal;
	sa.sa_flags = 0;
	sigemptyset(&sa.sa_mask);

	if (sigaction(SIGTERM, &sa, NULL) < 0)
		exit_error_perror(data, "sigaction", true);
}

void print_banner(t_data *data)
{
	printf(
			" ____  _     _      _ _ _     _       _   \n"
			"|    \\|_|___| |_   | | | |___| |_ ___| |  \n" 
			"|  |  | |_ -| '_|  | | | | .'|  _|  _|   |\n"
			"|____/|_|___|_,_|  |_____|__,|_| |___|_|_|\n");
	printf("\nMonitoring paths:\n");
	for (t_node *p = data->head; p != NULL; p = p->next)
		printf("- %s\n", p->path);
	printf("\nStop the daemon by sending SIGTERM (kill -15 <pid>) or via a system monitor (top/htop/btop).\n");
}

int main(int argc, char **argv)
{
	t_data data;

	if (geteuid() != 0)
		exit_error(&data, "program must be run as root", false);

	memset(&data, 0, sizeof(t_data));

	if (!check_paths(argc, argv))
		exit_error(&data, "wrong argument", false);
	if (!ensure_logfile(DEFAULT_LOG_OUTPUT))
		exit_error(&data, "logfile location error", false);
	parse(&data, argc, argv);

	print_banner(&data);
	
	daemonize(&data);
	setup_signal(&data);
	monitoring(&data);
	exit_success(&data, true);
}