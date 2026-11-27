// ############################## INCLUDE SECTION ######################################
#include <stdio.h>  // printf(), fgets()
#include <string.h> // strtok(), strcmp(), strdup()
#include <stdlib.h> // free(), malloc()
#include <unistd.h> // fork(), execvp(), chdir(), getcwd()
#include <sys/types.h>
#include <sys/wait.h> // waitpid()
#include <sys/stat.h>
#include <fcntl.h> // open(), creat(), close()
#include <time.h>
#include <errno.h>
#include <signal.h>
// ######################################################################################

// ############################## DEFINE SECTION ########################################
#define MAX_LINE_LENGTH 1024
#define BUFFER_SIZE 64
#define REDIR_SIZE 2
#define PIPE_SIZE BUFFER_SIZE
#define MAX_HISTORY_SIZE 128
#define MAX_COMMAND_NAME_LENGTH 128

#define PROMPT_FORMAT "%F %T "
#define PROMPT_MAX_LENGTH 64

#define TOFILE_DIRECT ">"
#define APPEND_TOFILE_DIRECT ">>"
#define FROMFILE "<"
#define PIPE_OPT "|"
// ######################################################################################


// ############################## GLOBAL VARIABLES SECTION ##############################
int running = 1;

// Background process reaper
void sigchld_handler(int sig) {
    (void)sig;
    while (waitpid(-1, NULL, WNOHANG) > 0);
}
// ######################################################################################


/**
 * Initialize shell welcome banner
 */
void init_shell() {
    printf("**********************************************************************\n");
    printf("  #####                                    #####                              \n");
    printf(" #     # # #    # #####  #      ######    #     # #    # ###### #      #      \n");
    printf(" #       # ##  ## #    # #      #         #       #    # #      #      #      \n");
    printf("  #####  # # ## # #    # #      #####      #####  ###### #####  #      #      \n");
    printf("       # # #    # #####  #      #               # #    # #      #      #      \n");
    printf(" #     # # #    # #      #      #         #     # #    # #      #      #      \n");
    printf("  #####  # #    # #      ###### ######     #####  #    # ###### ###### ###### \n");
    printf("**********************************************************************\n");
    char *username = getenv("USER");
    if (username == NULL) {
        username = getenv("USERNAME");
    }
    if (username != NULL) {
        printf("\nCurrent user: @%s\n", username);
    }
    printf("\n");
}

char *get_current_dir() {
    static char cwd[FILENAME_MAX];
    char *result = getcwd(cwd, sizeof(cwd));
    return result ? result : "";
}

/**
 * Construct shell prompt string: YYYY-MM-dd HH:MM:SS username
 * @return prompt string
 */
char *prompt() {
    static char *_prompt = NULL;
    time_t now;
    struct tm *tmp;
    size_t size;

    if (_prompt == NULL) {
        _prompt = malloc(PROMPT_MAX_LENGTH * sizeof(char));
        if (_prompt == NULL) {
            perror("Error: Unable to allocate memory");
            exit(EXIT_FAILURE);
        }
    }

    now = time(NULL);
    if (now == -1) {
        fprintf(stderr, "Error: Cannot get current timestamp\n");
        exit(EXIT_FAILURE);
    }

    tmp = localtime(&now);
    if (tmp == NULL) {
        fprintf(stderr, "Error: Cannot format timestamp\n");
        exit(EXIT_FAILURE);
    }

    size = strftime(_prompt, PROMPT_MAX_LENGTH, PROMPT_FORMAT, tmp);
    if (size == 0) {
        fprintf(stderr, "Error: Cannot convert time to string\n");
        exit(EXIT_FAILURE);
    }

    char *username = getenv("USER");
    if (username == NULL) {
        username = getenv("USERNAME");
    }
    if (username != NULL) {
        strncat(_prompt, username, PROMPT_MAX_LENGTH - strlen(_prompt) - 1);
    }
    return _prompt;
}

/**
 * Print error message with timestamp prompt
 */
void error_alert(char *msg) {
    printf("%s %s\n", prompt(), msg);
}

/**
 * Remove trailing newline character from string
 */
void remove_end_of_line(char *line) {
    int i = 0;
    while (line[i] != '\0' && line[i] != '\n' && line[i] != '\r') {
        i++;
    }
    line[i] = '\0';
}

/**
 * Read line from standard input
 */
void read_line(char *line) {
    char *ret = fgets(line, MAX_LINE_LENGTH, stdin);

    if (ret == NULL) {
        printf("\n");
        exit(EXIT_SUCCESS);
    }

    remove_end_of_line(line);

    if (strcmp(line, "exit") == 0 || strcmp(line, "quit") == 0) {
        exit(EXIT_SUCCESS);
    }
}

// Parser

/**
 * Parse input string into argument tokens array
 * Detects trailing '&' for background execution
 */
void parse_command(char *input_string, char **argv, int *wait) {
    int i = 0;
    for (i = 0; i < BUFFER_SIZE; i++) {
        argv[i] = NULL;
    }

    // Trim trailing whitespace
    int len = strlen(input_string);
    while (len > 0 && (input_string[len - 1] == ' ' || input_string[len - 1] == '\t')) {
        input_string[--len] = '\0';
    }

    if (len == 0) {
        *wait = 1;
        argv[0] = NULL;
        return;
    }

    // Check for trailing '&'
    if (input_string[len - 1] == '&') {
        *wait = 0;
        input_string[len - 1] = '\0';
        len = strlen(input_string);
        while (len > 0 && (input_string[len - 1] == ' ' || input_string[len - 1] == '\t')) {
            input_string[--len] = '\0';
        }
    } else {
        *wait = 1;
    }

    i = 0;
    char *token = strtok(input_string, " \t");
    while (token != NULL && i < BUFFER_SIZE - 1) {
        argv[i++] = token;
        token = strtok(NULL, " \t");
    }
    argv[i] = NULL;
}

/**
 * Check if redirection operator is present in argv
 * @return index of redirection operator, or 0 if none
 */
int is_redirect(char **argv) {
    int i = 0;
    while (argv[i] != NULL) {
        if (strcmp(argv[i], TOFILE_DIRECT) == 0 || strcmp(argv[i], APPEND_TOFILE_DIRECT) == 0 || strcmp(argv[i], FROMFILE) == 0) {
            return i;
        }
        i++;
    }
    return 0;
}

/**
 * Check if pipe operator '|' is present in argv
 * @return index of pipe operator, or 0 if none
 */
int is_pipe(char **argv) {
    int i = 0;
    while (argv[i] != NULL) {
        if (strcmp(argv[i], PIPE_OPT) == 0) {
            return i;
        }
        i++;
    }
    return 0;
}

/**
 * Parse redirection operator and target filename from argv
 */
void parse_redirect(char **argv, char **redirect_argv, int redirect_index) {
    redirect_argv[0] = strdup(argv[redirect_index]);
    if (argv[redirect_index + 1] != NULL) {
        redirect_argv[1] = strdup(argv[redirect_index + 1]);
    } else {
        redirect_argv[1] = NULL;
    }
    argv[redirect_index] = NULL;
    if (argv[redirect_index + 1] != NULL) {
        argv[redirect_index + 1] = NULL;
    }
}

/**
 * Parse pipe command into two separate argument lists
 */
void parse_pipe(char **argv, char **child01_argv, char **child02_argv, int pipe_index) {
    int i = 0;
    for (i = 0; i < pipe_index; i++) {
        child01_argv[i] = strdup(argv[i]);
    }
    child01_argv[i] = NULL;

    i = pipe_index + 1;
    int j = 0;
    while (argv[i] != NULL && j < BUFFER_SIZE - 1) {
        child02_argv[j++] = strdup(argv[i]);
        i++;
    }
    child02_argv[j] = NULL;
}

// Execution

/**
 * Execute child process command using execvp
 */
void exec_child(char **argv) {
    if (execvp(argv[0], argv) < 0) {
        fprintf(stderr, "%s: command not found\n", argv[0]);
        exit(127);
    }
}

/**
 * Redirect stdin from file: cmd < file
 */
void exec_child_overwrite_from_file(char **argv, char **dir) {
    if (dir[1] == NULL) {
        fprintf(stderr, "Error: Missing filename for input redirection\n");
        exit(EXIT_FAILURE);
    }
    int fd_in = open(dir[1], O_RDONLY);
    if (fd_in == -1) {
        perror("Error: Redirect input failed");
        exit(EXIT_FAILURE);
    }

    dup2(fd_in, STDIN_FILENO);

    if (close(fd_in) == -1) {
        perror("Error: Closing input failed");
        exit(EXIT_FAILURE);
    }
    exec_child(argv);
}

/**
 * Redirect stdout to file (overwrite): cmd > file
 */
void exec_child_overwrite_to_file(char **argv, char **dir) {
    if (dir[1] == NULL) {
        fprintf(stderr, "Error: Missing filename for output redirection\n");
        exit(EXIT_FAILURE);
    }
    int fd_out = open(dir[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd_out == -1) {
        perror("Error: Redirect output failed");
        exit(EXIT_FAILURE);
    }
    dup2(fd_out, STDOUT_FILENO);
    if (close(fd_out) == -1) {
        perror("Error: Closing output failed");
        exit(EXIT_FAILURE);
    }

    exec_child(argv);
}

/**
 * Redirect stdout to file (append): cmd >> file
 */
void exec_child_append_to_file(char **argv, char **dir) {
    if (dir[1] == NULL) {
        fprintf(stderr, "Error: Missing filename for append redirection\n");
        exit(EXIT_FAILURE);
    }
    int fd_out = open(dir[1], O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd_out == -1) {
        perror("Error: Redirect output failed");
        exit(EXIT_FAILURE);
    }
    dup2(fd_out, STDOUT_FILENO);
    if (close(fd_out) == -1) {
        perror("Error: Closing output failed");
        exit(EXIT_FAILURE);
    }
    exec_child(argv);
}

/**
 * Execute two commands connected via pipe: cmd1 | cmd2
 */
void exec_child_pipe(char **argv_in, char **argv_out) {
    int fd[2];
    // fd[0]: read end, fd[1]: write end
    if (pipe(fd) == -1) {
        perror("Error: Pipe failed");
        exit(EXIT_FAILURE);
    }

    // child 1: write output to pipe write end
    if (fork() == 0) {
        dup2(fd[1], STDOUT_FILENO);
        close(fd[0]);
        close(fd[1]);
        exec_child(argv_in);
        exit(EXIT_SUCCESS);
    }

    // child 2: read input from pipe read end
    if (fork() == 0) {
        dup2(fd[0], STDIN_FILENO);
        close(fd[1]);
        close(fd[0]);
        exec_child(argv_out);
        exit(EXIT_SUCCESS);
    }

    // Parent closes both ends and reaps both children
    close(fd[0]);
    close(fd[1]);
    wait(NULL);
    wait(NULL);    
}

// History
void set_prev_command(char *history, char *line) {
    strcpy(history, line);
}

char *get_prev_command(char *history) {
    if (history[0] == '\0') {
        fprintf(stderr, "No commands in history\n");
        return NULL;
    }
    return history;
}

// Built-in commands
int simple_shell_cd(char **args);
int simple_shell_help(char **args);
int simple_shell_exit(char **args);
void exec_command(char **args, char **redir_argv, int wait, int res);

char *builtin_str[] = {
    "cd",
    "help",
    "exit"
};

int (*builtin_func[])(char **) = {
    &simple_shell_cd,
    &simple_shell_help,
    &simple_shell_exit
};

int simple_shell_num_builtins() {
    return sizeof(builtin_str) / sizeof(char *);
}

int simple_shell_cd(char **argv) {
    if (argv[1] == NULL) {
        // Default to HOME directory if no argument provided
        char *home = getenv("HOME");
        if (home == NULL || chdir(home) != 0) {
            fprintf(stderr, "Error: Expected argument to \"cd\"\n");
        }
    } else {
        if (chdir(argv[1]) != 0) {
            perror("Error");
        }
    }
    return 1;
}

int simple_shell_help(char **argv) {
    static char help_team_information[] =
        "=====================================================\n"
        "             A SIMPLE UNIX SHELL\n"
        "Maintained & Extended by: Naguru Sai Manoj Bhargav\n"
        "Original Base: Le Nhut Nam & Dang-Khoa Doan (Operating Systems)\n"
        "GitHub: https://github.com/ManojBhargav77/Simple_Shell\n"
        "=====================================================\n"
        "A lightweight UNIX command interpreter replicating core functionalities\n"
        "of a standard UNIX shell (sh).\n\n"
        "Features:\n"
        "  - Foreground & background execution with trailing '&'\n"
        "  - I/O redirection: '>' (overwrite), '>>' (append), '<' (input)\n"
        "  - Inter-process communication using single pipe '|'\n"
        "  - Command history rerun using '!!'\n"
        "  - Built-in commands: cd, help, exit\n\n"
        "Built-in Commands:\n"
        "  cd <path>     Change current working directory\n"
        "  help          Display help and usage information\n"
        "  exit          Exit the shell\n";
    static char help_cd_command[] = "Usage: cd <directory>\nChange the current working directory to the specified path.\n";
    static char help_exit_command[] = "Usage: exit\nTerminate the shell session.\n";

    if (strcmp(argv[0], "help") == 0 && argv[1] == NULL) {
        printf("%s", help_team_information);
        return 0;
    }

    if (strcmp(argv[1], "cd") == 0) {
        printf("%s", help_cd_command);
    } else if (strcmp(argv[1], "exit") == 0) {
        printf("%s", help_exit_command);
    } else {
        printf("Error: Unknown command. Type 'help' for available options.\n");
        return 1;
    }
    return 0;
}

int simple_shell_exit(char **args) {
    (void)args;
    running = 0;
    return running;
}

int simple_shell_history(char *history, char **redir_args) {
    char *cur_args[BUFFER_SIZE];
    char cur_command[MAX_LINE_LENGTH];
    int t_wait;

    if (history[0] == '\0' || strcmp(history, "No commands in history") == 0) {
        fprintf(stderr, "No commands in history\n");
        return 1;
    }
    strcpy(cur_command, history);
    printf("%s\n", cur_command);
    parse_command(cur_command, cur_args, &t_wait);
    if (cur_args[0] == NULL) {
        return 0;
    }
    int res = 0;
    exec_command(cur_args, redir_args, t_wait, res);
    return res;
}

int simple_shell_redirect(char **args, char **redir_argv) {
    int redir_op_index = is_redirect(args);
    if (redir_op_index != 0) {
        parse_redirect(args, redir_argv, redir_op_index);
        if (strcmp(redir_argv[0], ">") == 0) {
            exec_child_overwrite_to_file(args, redir_argv);
        } else if (strcmp(redir_argv[0], "<") == 0) {
            exec_child_overwrite_from_file(args, redir_argv);
        } else if (strcmp(redir_argv[0], ">>") == 0) {
            exec_child_append_to_file(args, redir_argv);
        }
        return 1;
    }
    return 0;
}

int simple_shell_pipe(char **args) {
    int pipe_op_index = is_pipe(args);
    if (pipe_op_index != 0) {  
        char *child01_arg[BUFFER_SIZE];
        char *child02_arg[BUFFER_SIZE];   
        parse_pipe(args, child01_arg, child02_arg, pipe_op_index);
        exec_child_pipe(child01_arg, child02_arg);
        return 1;
    }
    return 0;
}

void exec_command(char **args, char **redir_argv, int wait, int res) {
    if (args[0] == NULL) {
        return;
    }

    // Check built-in commands
    for (int i = 0; i < simple_shell_num_builtins(); i++) {
        if (strcmp(args[0], builtin_str[i]) == 0) {
            (*builtin_func[i])(args);
            res = 1;
            return;
        }
    }

    if (res == 0) {
        int status;

        pid_t pid = fork();
        if (pid == 0) {
            // Restore default SIGINT in child
            signal(SIGINT, SIG_DFL);

            if (res == 0) res = simple_shell_redirect(args, redir_argv);
            if (res == 0) res = simple_shell_pipe(args);
            if (res == 0) exec_child(args);
            exit(EXIT_SUCCESS);

        } else if (pid < 0) {
            perror("Error: Error forking");
            exit(EXIT_FAILURE);
        } else {
            // Parent process
            if (wait == 1) {
                waitpid(pid, &status, WUNTRACED);
            }
        }
    }
}

int main(void) {
    char *args[BUFFER_SIZE];
    char line[MAX_LINE_LENGTH];
    char t_line[MAX_LINE_LENGTH];
    char history[MAX_LINE_LENGTH] = "No commands in history";
    char *redir_argv[REDIR_SIZE];
    int wait;
    int res = 0;

    // Signal handlers: reap background processes and ignore SIGINT in parent shell
    signal(SIGCHLD, sigchld_handler);
    signal(SIGINT, SIG_IGN);

    init_shell();

    while (running) {
        printf("%s:%s> ", prompt(), get_current_dir());
        fflush(stdout);

        read_line(line);

        // Keep copy for history
        strcpy(t_line, line);

        parse_command(line, args, &wait);

        if (args[0] == NULL) {
            continue;
        }

        if (strcmp(args[0], "!!") == 0) {
            res = simple_shell_history(history, redir_argv);
        } else {
            set_prev_command(history, t_line);
            exec_command(args, redir_argv, wait, res);
        }
        res = 0;
    }
    return 0;
}
