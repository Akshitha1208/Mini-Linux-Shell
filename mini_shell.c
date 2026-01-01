#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>

#define MAX_CMD 1024
#define MAX_ARGS 100
#define MAX_JOBS 50

/* ---------------- JOB STRUCT ---------------- */
typedef struct {
    pid_t pid;
    char cmd[MAX_CMD];
    int running;
} Job;

Job jobs[MAX_JOBS];
int job_count = 0;

/* ---------------- SIGNAL HANDLER ---------------- */
void sigint_handler(int sig) {
    printf("\nmini-shell> ");
    fflush(stdout);
}

/* ---------------- JOB MANAGEMENT ---------------- */
void add_job(pid_t pid, char *cmd) {
    jobs[job_count].pid = pid;
    strcpy(jobs[job_count].cmd, cmd);
    jobs[job_count].running = 1;
    job_count++;
}

void list_jobs() {
    for (int i = 0; i < job_count; i++) {
        if (jobs[i].running)
            printf("[%d] Running %s\n", jobs[i].pid, jobs[i].cmd);
    }
}

void fg_command(pid_t pid) {
    for (int i = 0; i < job_count; i++) {
        if (jobs[i].pid == pid && jobs[i].running) {
            kill(pid, SIGCONT);
            jobs[i].running = 0;
            waitpid(pid, NULL, 0);
            return;
        }
    }
    printf("fg: process not found\n");
}

/* ---------------- PARSER ---------------- */
void parse_input(char *input, char **args, int *background) {
    int i = 0;
    *background = 0;

    char *token = strtok(input, " \t\n");
    while (token != NULL) {
        if (strcmp(token, "&") == 0) {
            *background = 1;
        } else {
            args[i++] = token;
        }
        token = strtok(NULL, " \t\n");
    }
    args[i] = NULL;
}

/* ---------------- REDIRECTION ---------------- */
void handle_redirection(char **args) {
    for (int i = 0; args[i] != NULL; i++) {
        if (strcmp(args[i], ">") == 0) {
            int fd = open(args[i + 1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            dup2(fd, STDOUT_FILENO);
            close(fd);
            args[i] = NULL;
        }
        if (strcmp(args[i], "<") == 0) {
            int fd = open(args[i + 1], O_RDONLY);
            dup2(fd, STDIN_FILENO);
            close(fd);
            args[i] = NULL;
        }
    }
}

/* ---------------- EXECUTE NORMAL COMMAND ---------------- */
void execute_command(char **args, int background, char *original_cmd) {
    pid_t pid = fork();

    if (pid == 0) {
        signal(SIGINT, SIG_DFL);
        handle_redirection(args);
        execvp(args[0], args);
        perror("exec failed");
        exit(1);
    } 
    else if (pid > 0) {
        if (background) {
            add_job(pid, original_cmd);
            printf("[Background PID %d]\n", pid);
        } else {
            waitpid(pid, NULL, 0);
        }
    } 
    else {
        perror("fork failed");
    }
}

/* ---------------- PIPE SUPPORT ---------------- */
void execute_pipe(char *cmd1, char *cmd2) {
    int pipefd[2];
    pipe(pipefd);

    char *args1[MAX_ARGS];
    char *args2[MAX_ARGS];
    int bg;

    parse_input(cmd1, args1, &bg);
    parse_input(cmd2, args2, &bg);

    if (fork() == 0) {
        dup2(pipefd[1], STDOUT_FILENO);
        close(pipefd[0]);
        close(pipefd[1]);
        execvp(args1[0], args1);
        perror("pipe exec1 failed");
        exit(1);
    }

    if (fork() == 0) {
        dup2(pipefd[0], STDIN_FILENO);
        close(pipefd[1]);
        close(pipefd[0]);
        execvp(args2[0], args2);
        perror("pipe exec2 failed");
        exit(1);
    }

    close(pipefd[0]);
    close(pipefd[1]);
    wait(NULL);
    wait(NULL);
}

/* ---------------- MAIN ---------------- */
int main() {
    char input[MAX_CMD];
    char input_copy[MAX_CMD];
    char *args[MAX_ARGS];
    int background;

    signal(SIGINT, sigint_handler);

    while (1) {
        printf("mini-shell> ");
        fgets(input, MAX_CMD, stdin);
        strcpy(input_copy, input);

        if (strncmp(input, "exit", 4) == 0)
            break;

        if (strncmp(input, "jobs", 4) == 0) {
            list_jobs();
            continue;
        }

        if (strncmp(input, "fg", 2) == 0) {
            pid_t pid = atoi(input + 3);
            fg_command(pid);
            continue;
        }

        if (strncmp(input, "cd", 2) == 0) {
            chdir(strtok(input + 3, "\n"));
            continue;
        }

        if (strchr(input, '|')) {
            char *cmd1 = strtok(input, "|");
            char *cmd2 = strtok(NULL, "|");
            execute_pipe(cmd1, cmd2);
            continue;
        }

        parse_input(input, args, &background);
        if (args[0] != NULL) {
            execute_command(args, background, input_copy);
        }
    }

    return 0;
}


