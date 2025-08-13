#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include <sys/wait.h>

const char* FIFO_PATH = "/tmp/sample_fifo";
const int MESSAGE_SIZE = 1024;

int main(int argc, void **argv) {
	pid_t pid;
	int fifo_status = mkfifo(FIFO_PATH, 0666);
	if (fifo_status == -1 && errno != EEXIST)
	{
		perror("mkfifo");
		exit(1);
	}

	pid = fork();
	if (pid < 0) {
		perror("Failed to create child process\n");
		exit(1);
	}

	if (pid == 0) {
		//Producer
		int fd = open(FIFO_PATH, O_WRONLY);
		char buffer[MESSAGE_SIZE];
		while (1) {
			memset(buffer, 0, sizeof(buffer));
			printf("Enter a message: ");
			fgets(buffer, sizeof(buffer), stdin);
			buffer[strcspn(buffer, "\r\n")] = '\0';

			int len = write(fd, buffer, strlen(buffer));
			if (len == -1) {
				perror("write failed\n");
				break;
			}
		}
		close(fd);
		exit(0);
	} else {
		//Consumer
		int fd = open(FIFO_PATH, O_RDONLY);
		char buffer[MESSAGE_SIZE];
		while(1) {
			memset(buffer, 0, sizeof(buffer));
			int len = read(fd, buffer, sizeof(buffer));
			if (len == 0) {
				printf("EOF\n");
				break;
			} else if (len == -1) {
				perror("read failed\n");
				break;
			} else {
				if (len < MESSAGE_SIZE) {
					buffer[len] = '\0';
					printf("Read %d bytes: %s\n", len, buffer);
				}
			}
		}
		close(fd);
		wait(NULL);
		exit(0);
	}

	return 0;
}
