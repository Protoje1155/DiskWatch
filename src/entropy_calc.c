# include "disk_watch.h"

void handle_entropy(t_data *data, char *symlink_path, t_node *p)
{
	char sample_buf[SAMPLE_SIZE];
	int fd = open(symlink_path, O_RDONLY | O_CLOEXEC);
	if (fd == -1)
		return ;
	ssize_t n = read(fd, sample_buf, sizeof(sample_buf));
	close(fd);
	if (n <= 0)
		return ;
	/*
		Shannon entropy formula:
			255
		H = -∑ pi log2(pi)
			i=0

		code explanation:
		sampel_buf[i] is a byte read from the file (0–255).
		Use that byte as an index into the counts array.
		Increment the count for that byte.
		So counts[buf[i]] is the current count of how many times that byte has appeared so far.
	*/

	uint64_t counts[256];
	memset(counts, 0, sizeof(counts));
	for (ssize_t i = 0; i < n; i++)
		counts[(unsigned char)sample_buf[i]]++;

	double entropy = 0.0;
	for (int i = 0; i < 256; i++)
	{
		if (counts[i] > 0)
		{
			double p = (double)counts[i] / n;
			entropy -= p * log2(p);
		}
	}
	if (data->debug)
		printf("[DEBUG] Entropy changed: %s %.4f\n", symlink_path, entropy);
	if (entropy >= ENTROPY_THRESHOLD)
	{
		printf("[WARNING] High entropy detected! Possible cryptographic activity.\n"
				"         Monitored Path : %s\n"
				"         File           : %s\n"
				"         PID            : %d\n"
				"         Command        : %s\n"
				"         Entropy        : %.4f bits/byte\n"
				"         Threshold      : %.2f bits/byte\n",
				p->path,
				symlink_path,
				p->last_pid,
				p->last_cmd,
				entropy,
				ENTROPY_THRESHOLD);
	}
}