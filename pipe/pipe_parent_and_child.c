#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/types.h>
#include <fcntl.h>


int main(int argc, char** argv)
{
	int pipefd[2];
	pid_t pid;

	if (pipe(pipefd) == -1) {
		perror("pipe");
		exit(1);
	}

	pid = fork();
	if (pid == -1) {
		perror("Failed to create child process");
		exit(1);
	}

	if (pid == 0) {
		/* Child process */
		close(pipefd[0]); // Close read pipe
		printf("Child write %d\n", pipefd[1]);
		write(pipefd[1], "test", 5);
		close(pipefd[1]);
		exit(0);
	} else {
		// Parent process
		char buf[5];
        	close(pipefd[1]);
		sleep(1);
		if (fcntl(pipefd[0], F_SETFL, O_NONBLOCK) == -1)
        	{
			perror("fcntl");
			exit(1);
		}
		while (1) {
			int ret = read(pipefd[0], buf, 5);
			if (ret == -1) {
				if (errno == EAGAIN || errno == EWOULDBLOCK) {
					perror("PARENT Read");
					sleep(1);
                		} else {
					perror("read");
					exit(1);
				}
			} else {
					printf("PARENT Read %d: %s\n", pipefd[0], buf);
					break;
			}
        	}

		close(pipefd[0]);
	}

	return 0;
}
