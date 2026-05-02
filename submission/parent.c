/* Assignment 3 - parent: makes 4 children, one pipe shared with child 2 and 3 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <directory> <exclude-file>\n", argv[0]);
        exit(1);
    }

    char *dirpath = argv[1];
    char *exclude_path = argv[2];

    int pipefd[2];
    if (pipe(pipefd) == -1) {
        perror("pipe");
        exit(1);
    }

    pid_t pids[5];
    int i;

    for (i = 1; i <= 4; i++) {
        pid_t pid = fork();

        if (pid < 0) {
            perror("fork");
            exit(1);
        }

        if (pid == 0) {
            /* child 1: hand off to ./child1 to sort the files */
            if (i == 1) {
                close(pipefd[0]);
                close(pipefd[1]);

                char *args[] = {"./child1", dirpath, exclude_path, NULL};
                execv("./child1", args);
                perror("execv child1");
                exit(1);
            }

            /* child 2: pick a number, send it through the pipe */
            else if (i == 2) {
                close(pipefd[0]);

                srand(getpid() + getppid());
                int num = rand() % 11;

                printf("Child 2 (PID=%d) generated random number: %d\n", getpid(), num);

                if (write(pipefd[1], &num, sizeof(num)) < 0)
                    perror("write");
                close(pipefd[1]);
                exit(0);
            }

            /* child 3: same idea, same pipe */
            else if (i == 3) {
                close(pipefd[0]);

                srand(getpid() + getppid() + 7);
                int num = rand() % 11;

                printf("Child 3 (PID=%d) generated random number: %d\n", getpid(), num);

                if (write(pipefd[1], &num, sizeof(num)) < 0)
                    perror("write");
                close(pipefd[1]);
                exit(0);
            }

            /* child 4: wait a bit so the others go first, then exec date */
            else if (i == 4) {
                close(pipefd[0]);
                close(pipefd[1]);

                sleep(3);

                printf("Child 4 (PID=%d) printing the current date:\n", getpid());

                execl("/bin/date", "date", NULL);
                perror("execl date");
                exit(1);
            }
        }
        else {
            pids[i] = pid;
        }
    }

    /* parent doesn't write, drop the write end */
    close(pipefd[1]);

    int status;
    int num2 = 0, num3 = 0;

    /* wait on child 2, grab its number */
    waitpid(pids[2], &status, 0);
    if (read(pipefd[0], &num2, sizeof(num2)) < 0)
        perror("read");
    printf("Parent: read random number from second child: %d\n", num2);

    /* same for child 3 */
    waitpid(pids[3], &status, 0);
    if (read(pipefd[0], &num3, sizeof(num3)) < 0)
        perror("read");
    printf("Parent: read random number from third child: %d\n", num3);

    close(pipefd[0]);

    /* whoever rolled higher wins */
    if (num2 > num3)
        printf("Parent: Winner is the second child (PID=%d) with %d.\n", pids[2], num2);
    else if (num3 > num2)
        printf("Parent: Winner is the third child (PID=%d) with %d.\n", pids[3], num3);
    else
        printf("Parent: It's a tie at %d.\n", num2);

    /* not waiting on child 1 or child 4 - they finish on their own */

    return 0;
}
