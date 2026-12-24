#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

void gsh_loop(void);
char * gsh_read_line(void);
char ** gsh_split_line(char *);
int gsh_launch(char** args);
int gsh_execute(char** args);
int gsh_redirect_output(char** args);

/*
    Function Declarations for builtin shell commands!
*/
int gsh_cd(char **args);
int gsh_help(char **args);
int gsh_exit(char **args);

int gsh_num_builtins();

/*
    Array of builtin commands, followed by an array of their corresponding functions
*/
// array holds pointers to strings, not strings themselves
char *builtin_str[] = {
    "cd",
    "help",
    "exit"
};

// Array of function pointers :o
int (*builtin_func[]) ( char **) = {
    // pointer to function gsh_cd and so on
    &gsh_cd,
    &gsh_help,
    &gsh_exit
};

int main(int argc, char **argv)
{
  // Load config files, if any.

  // Run command loop.
  gsh_loop();

  // Perform any shutdown/cleanup.

  return EXIT_SUCCESS;
}

void gsh_loop(void) {
    char *line;
    char **args;
    // variable to check when we end the program. 0 means stop, 1 means continue
    int status;

    do{
        printf("₍^. .^₎ > ");
        line = gsh_read_line();
       
        args = gsh_split_line(line);
        // the execute function runs the user's inputted command and returns the status, which is an int. 0 being false and 1 being true.
        status = gsh_execute(args);

        // line and args use malloc, so free after executing the program
        free(line);
        // free(args);
    }
    while (status);
}
# define GSH_RL_BUFSIZE 1024

char * gsh_read_line(void) {
    int bufsize = GSH_RL_BUFSIZE;
    // int to keep track of where we are in buffer array
    int position = 0;
    // buffer is a pointer to the start of the memory address allocated for user input. List of empty char size slots in memory
    char *buffer = malloc(sizeof(char)*bufsize);
    // var to hold input char int from getchar()
    int c;

    // if there's a problem allocating error (buffer is NULL), return an error message and exit the program
    if (!buffer){
        fprintf(stderr, "gsh: Allocation error (っ◞‸◟ c)\n");
        exit(EXIT_FAILURE);
    }

    while(1){
        // Read a character
        c = getchar();

        // If we hit EOF or a newline(since the shell looks for a one line command), replace it with a null character and return.
        if (c == EOF || c == '\n'){
            buffer[position] = '\0';
            return buffer;
        }
        else{
            buffer[position] = c;
        }
        // move forward in the buffer array
        position++;

        if (position >= bufsize){
            bufsize += GSH_RL_BUFSIZE;
            buffer = realloc(buffer, bufsize);   
        }
        if (!buffer){
            fprintf(stderr, "gsh: Allocation error (っ◞‸◟ c)\n");
            exit(EXIT_FAILURE);
        }
    }
}

#define GSH_TOK_BUFSIZE 64
#define GSH_TOK_DELIM " \t\r\n\a"
char ** gsh_split_line(char * line){
    int bufsize = GSH_TOK_BUFSIZE;
    int position = 0; 

    // declare a pointer to an empty array of pointers
    char **tokens = malloc(bufsize * sizeof(char*));
    // declare pointer var for holding individual tokens
    char *token;

    // handle if tokens can't successfully allocate memory
    if (!tokens){
        fprintf(stderr, "gsh: Allocation error (っ◞‸◟ c)\n");
        exit(EXIT_FAILURE);
    }

    token = strtok(line, GSH_TOK_DELIM);

    while (token != NULL){
        tokens[position] = token;
        position++;

        if (position >= bufsize){
            bufsize += GSH_TOK_BUFSIZE;
            tokens = realloc(tokens, bufsize * sizeof(char*));

            if (!tokens){
                fprintf(stderr, "gsh: Allocation error (っ◞‸◟ c)\n");
                exit(EXIT_FAILURE);
            }
        }
        token = strtok(NULL, GSH_TOK_DELIM);
    }
    tokens[position] = NULL;
    return tokens;
}

// function to launch processes (run user's command)
int gsh_launch(char** args){
    pid_t pid, wpid;
    int status;

    // two programs run simultaneously: one (child) runs if (or elif) branch, other (parent) runs else branch and waits for child.
    pid = fork();

    // this is the child process! Here, we want to run command by user.
    if (pid==0){

        if (gsh_redirect_output(args) == -1){
            exit(EXIT_FAILURE);
        }
        // this is what runs the command. if it returns -1, print error message and exit.
        // if execvp doesnt find args[0] in directories in PATH, returns -1
        // if execvp succeeds, the child is replaced by the new program and the rest of the code doesn't run.
        if (execvp(args[0], args) == -1){
            perror("gsh");
        }
        exit(EXIT_FAILURE);
    }
    else if(pid < 0){
        perror("gsh");
    }
    // this is the parent process. it waits until the child is finished.
    else {
        do {
            wpid = waitpid(pid, &status, WUNTRACED);
        }
        while(!WIFEXITED(status) && !WIFSIGNALED(status));
    }    
    // return 1 to signal to loop to prompt again
    return 1;
}

// returns size of the builtin_str array.
int gsh_num_builtins() {
    return sizeof(builtin_str) / sizeof(char *);
}

/*
    Builtin function implementations
*/

int gsh_cd(char **args) {
    if (args[1] == NULL){
        fprintf(stderr, "gsh: Expected argument to \"cd\" (•́ ᴖ •̀) \n");
    }
    // for chdir, 0 means success, -1 means failure
    else if (chdir(args[1]) != 0) {
        perror("gsh");
    }
    // whether or not chdir fails, return 1 to continue the shell
    return 1;  
}

int gsh_help(char **args) {
    int i;

    printf("Gloriele Mendoza's GSH (˶ᵔ ᵕ ᵔ˶)\n");
    printf("Type program names and arguments, and hit enter.\n");
    printf("The following programs are built into the shell:\n");
    printf("────── ⋆⋅☆⋅⋆ ──────\n");

    for (i = 0; i < gsh_num_builtins(); i++) {
        printf("%s\n", builtin_str[i]);
    }

    return 1;
}

int gsh_exit(char **args) {
    // return 0 so status in gsh_loop is signaled to stop looping.
    return 0;
}

// launches either a builtin or a process
int gsh_execute(char **args) {
    int i;

    // An empty command was entered
    if (args[0] == NULL){
        return 1;
    }
    for (i = 0; i < gsh_num_builtins(); i++) {
        // when strcmp returns 0, it means the strings are equal
        if (strcmp(args[0], builtin_str[i]) == 0){
            return builtin_func[i](args);
        }
    }
    return gsh_launch(args);
}

// function for output redirection. returns 0 if successful and -1 if failure
int gsh_redirect_output(char **args){
    int i;
    for (i = 0; args[i] != NULL; i++){
        if (strcmp(args[i], ">") == 0){
            if (args[i+1] == NULL){
                fprintf(stderr, "gsh: Expected filename after \">\" (•́ ᴖ •̀) \n");
                return -1;
            }

            // remove > and everything after so the initial command doesn't get confused
            args[i] = NULL;
            // fd means file descriptor
            int fd = open(args[i+1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd == -1){
                perror("open");
                return -1;
            }

            if (dup2(fd, STDOUT_FILENO) == -1){
                perror("dup2");
                return -1;
            }
            close(fd);
        }
    }
    return 0;
}