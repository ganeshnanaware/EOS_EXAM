#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include "ioctl.h"

#define DEVICE	"/dev/counter"
#define LOOPS	1000

static int read_counter(void)
{
	char buf[16];
	int fd;
	int n;
	fd = open(DEVICE, O_RDONLY);
	if(fd < 0)
	{
		perror("open");
		return -1;
	}
	n = read(fd, buf, sizeof(buf) - 1);
	if(n < 0)
	{
		perror("read");
		close(fd);
		return -1;
	}
	buf[n] = '\0';
	close(fd);
	return atoi(buf);
}

static void add_counter(int fd, int times)
{
	int i;
	for(i = 0; i < times; i++)
	{
		if(write(fd, "1", 1) < 0)
		{
			perror("write");
			return;
		}
	}
}

int main(void)
{
	int fd;
	int value;
	pid_t pid;

	printf("Opening Device...\n");
	fd = open(DEVICE, O_RDWR);
	if(fd < 0)
	{
		perror("open");
		return 1;
	}

	value = 100;
	printf("Setting Counter Value: %d\n", value);
	if(ioctl(fd, COUNTER_SET, &value) < 0)
	{
		perror("ioctl set");
		close(fd);
		return 1;
	}
	printf("IOCTL SET: Successful\n");

	printf("\nReading Counter:\n");
	printf("Counter Value = %d\n", read_counter());

	printf("\nUpdating Counter:\n");
	if(write(fd, "50", 2) < 0)
	{
		perror("write");
		close(fd);
		return 1;
	}
	printf("Counter Value = %d\n", read_counter());

	printf("\nIOCTL GET:\n");
	if(ioctl(fd, COUNTER_GET, &value) < 0)
	{
		perror("ioctl get");
		close(fd);
		return 1;
	}
	printf("Counter Value = %d\n", value);

	printf("\nIOCTL RESET:\n");
	if(ioctl(fd, COUNTER_RESET) < 0)
	{
		perror("ioctl reset");
		close(fd);
		return 1;
	}
	printf("Counter Reset Successfully\n");

	printf("\nReading Counter:\n");
	printf("Counter Value = %d\n", read_counter());

	printf("\nConcurrent test:\n");
	pid = fork();
	if(pid < 0)
	{
		perror("fork");
		close(fd);
		return 1;
	}
	else if(pid == 0)
	{
		int cfd;
		close(fd);
		cfd = open(DEVICE, O_RDWR);
		if(cfd < 0)
		{
			perror("open");
			return 1;
		}
		printf("Process 2: Updating Counter\n");
		add_counter(cfd, LOOPS);
		close(cfd);
		return 0;
	}
	printf("Process 1: Updating Counter\n");
	add_counter(fd, LOOPS);
	wait(NULL);
	printf("Final counter value = %d (expected %d)\n", read_counter(), 2 * LOOPS);

	close(fd);
	return 0;
}
