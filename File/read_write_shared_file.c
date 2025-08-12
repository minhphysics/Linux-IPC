#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/wait.h>
#include <sys/file.h>
#include <signal.h>
#include <stdbool.h>

const char* shared_file = "/tmp/shared_file.txt";
#define MAX_SIZE 1024

void signal_handler(int signum, siginfo_t* siginfo, void* context)
{
    if (signum == SIGINT)
    {
        printf("Cleaning up shared file...\n");
        if (remove(shared_file) != 0)
        {
            perror("remove");
        }
        exit(0);
    }
}

/* Lock file, or wait until file is unlocked and lock file */
void lock_file_wait(int fd) {
	struct flock lock;
	memset(&lock, 0, sizeof(lock));
	lock.l_type = F_WRLCK; // Write lock
	lock.l_whence = SEEK_SET; // Relative to the start of the file
	lock.l_start = 0; // Start from the beginning of the file
	lock.l_len = 0; // Lock the whole file
	lock.l_pid = getpid();

	if (fcntl(fd, F_SETLKW, &lock) < 0)
		perror("Failed to lock file!\n");
}

/* Unlock file */
void unlock_file(int fd)
{
    struct flock lock;
    memset(&lock, 0, sizeof(lock));
    lock.l_type = F_UNLCK;
    lock.l_whence = SEEK_SET;
    lock.l_start = 0;
    lock.l_len = 0;
    lock.l_pid = getpid();

    if (fcntl(fd, F_SETLK, &lock) < 0)
    {
        perror("Failed to unlock file\n");
    }
}

int main(int argc, char** argv)
{
	pid_t pid = fork();
	if (pid < 0) {
		perror("Failed to create child process\n");
		exit(1);
	}

	if (pid == 0) {
		/* Child process (producer) */
		// Open (and create) shared file
		int number = 0;
		int fd = open(shared_file, O_RDWR | O_CREAT, 0666);
		if (fd < 0) {
			perror("Failed to open file to write");
			exit(1);
		}

		while (true) {
			char buf[MAX_SIZE];

			lock_file_wait(fd); //Lock file to write

			lseek(fd, 0, SEEK_END); // Move to the end of the file before writing
			sprintf(buf, "%d\n", number);
			write(fd, buf, strlen(buf));
			printf("Child write %d\n", number);
			number++;

			unlock_file(fd); // Unlock file

			sleep(1);
		}

		close(fd);
		exit(0);
	} else {
		/* Parent process (consumer) */
		struct sigaction act;
		act.sa_sigaction = signal_handler;
		act.sa_flags = SA_SIGINFO;
		sigaction(SIGINT, &act, NULL);

		int fd = open(shared_file, O_RDWR | O_CREAT, 0666);
		if (fd < 0) {
			perror("Failed to open file to read");
			exit(1);
		}

		while (true) {
			lock_file_wait(fd); //Lock file to read

			lseek(fd, 0, SEEK_SET); // Move to the start of the file before reading
			char buf[MAX_SIZE];
			int len = read(fd, buf, MAX_SIZE);
			if (len > 0) {
				buf[len] = '\0';
			}
			printf("Parent read %s\n", buf);
#if 0
			if (ftruncate(fd, 0) != 0) {
                		perror("ftruncate");
			}
#endif
			unlock_file(fd);

			sleep(1);
		}
		close(fd);
		wait(NULL);
	}

	return 0;
}
