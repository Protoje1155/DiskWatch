# include "disk_watch.h"

static bool is_special_path(char *path)
{
	char *specials[] = {"/", "/etc", "/bin", "/lib", "/usr", "/sys", "/dev", "/proc", "/tmp", "/var"};
	size_t n = sizeof(specials) / sizeof(specials[0]);
	for (size_t i = 0; i < n; ++i)
	{
		size_t len_special = strlen(specials[i]);
		if (strncmp(path, specials[i], len_special) == 0)
		{
			if (path[len_special] == '\0' || path[len_special] == '/')
				return true;
		}
	}
	return false;
}

static bool valid_path(char *path)
{
	struct stat st;

	if (is_special_path(path))
	{
		fprintf(stderr, "Path: %s is a special path and cannot be monitored.\n", path);
		return false;
	}
	
	if (stat(path, &st) != 0)
	{
		fprintf(stderr, "Path: %s does not exist.\n", path);
		return false;
	}

	if (S_ISDIR(st.st_mode) || S_ISREG(st.st_mode))
		return true;
	else
	{
		fprintf(stderr, "Path: %s is not a regular file or a directory.\n", path);
		return false;
	}
}

bool check_paths(int argc, char **argv)
{
	if (argc == 1)
		return valid_path(DEFAULT_MONITORING_PATH);
	for (int i = 1; i < argc; ++i)
	{
		if (!valid_path(argv[i]))
			return false;
	}
	return true;
}