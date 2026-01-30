#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <ctype.h>
#include <string.h>

/** Code for raw input - DO NOT MODIFY */
struct termios orig_termios;

void disableRawMode() {
    // Restore the original terminal attributes
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
}
 
void enableRawMode() {
    // Get the current terminal attributes
    tcgetattr(STDIN_FILENO, &orig_termios);
    // Ensure disableRawMode is called automatically when the program exits
    atexit(disableRawMode);

    struct termios raw = orig_termios;

    // Disable canonical mode (ICANON), echo (ECHO),
    // extended input processing (IEXTEN), and signal chars (ISIG)
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);

    // Set minimum number of characters for read() to return (VMIN) and timeout (VTIME)
    raw.c_cc[VMIN] = 1; // Read returns as soon as at least 1 character is available
    raw.c_cc[VTIME] = 0; // No wait time (0.0 seconds)

    // Apply the new terminal attributes
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}
/** END OF RAW INPUT CODE*/

#define BUFSIZE 128   			//use this for initial input buffer size

// Function to print the prompt
void print_prompt(const char *prompt) {
    write(STDOUT_FILENO, prompt, strlen(prompt));
}

// Function to handle backspace - erase character from terminal
void erase_char() {
    write(STDOUT_FILENO, "\b \b", 3);  // Move back, write space, move back again
}

// Function to read a line of input with backspace support
char* read_line(const char *prompt) {
    size_t bufsize = BUFSIZE;
    size_t position = 0;
    char *buffer = malloc(bufsize);
    char c;
    
    if (!buffer) {
        write(STDERR_FILENO, "Allocation error\n", strlen("Allocation error\n"));
        exit(1);
    }
    
    while (1) {
        ssize_t nread = read(STDIN_FILENO, &c, 1);
        
        if (nread <= 0) {
            // EOF or error
            free(buffer);
            return NULL;
        }
        
        // Handle Ctrl-D (EOT)
        if (c == 4) {
            free(buffer);
            return NULL;
        }
        
        // Handle newline - line is complete
        if (c == '\n' || c == '\r') {
            write(STDOUT_FILENO, "\n", 1);
            buffer[position] = '\0';
            return buffer;
        }
        
        // Handle backspace (0x08) and DEL (0x7f)
        if (c == '\b' || c == 127) {
            if (position > 0) {
                position--;
                erase_char();
            }
            continue;
        }
        
        // Ignore escape sequences (arrow keys start with ESC 0x1b)
        if (c == 27) {
            // Read and discard the next two characters of escape sequence
            char discard[2];
            read(STDIN_FILENO, discard, 1);
            if (discard[0] == '[') {
                read(STDIN_FILENO, discard, 1);
            }
            continue;
        }
        
        // Ignore other control characters except what we've handled
        if (c < 32 && c != '\n' && c != '\r') {
            continue;
        }
        
        // Normal printable character
        if (c >= 32 && c < 127) {
            // Check if we need more space
            if (position >= bufsize - 1) {
                bufsize += BUFSIZE;
                char *new_buffer = realloc(buffer, bufsize);
                if (!new_buffer) {
                    write(STDERR_FILENO, "Allocation error\n", strlen("Allocation error\n"));
                    free(buffer);
                    exit(1);
                }
                buffer = new_buffer;
            }
            
            buffer[position++] = c;
            write(STDOUT_FILENO, &c, 1);  // Echo the character
        }
    }
}

// Function to parse input into tokens
char** parse_line(char *line, int *argc) {
    int bufsize = 64;
    int position = 0;
    char **tokens = malloc(bufsize * sizeof(char*));
    char *token;
    
    if (!tokens) {
        write(STDERR_FILENO, "Allocation error\n", strlen("Allocation error\n"));
        exit(1);
    }
    
    token = strtok(line, " \t");
    while (token != NULL) {
        tokens[position++] = token;
        
        if (position >= bufsize) {
            bufsize += 64;
            char **new_tokens = realloc(tokens, bufsize * sizeof(char*));
            if (!new_tokens) {
                write(STDERR_FILENO, "Allocation error\n", strlen("Allocation error\n"));
                free(tokens);
                exit(1);
            }
            tokens = new_tokens;
        }
        
        token = strtok(NULL, " \t");
    }
    tokens[position] = NULL;
    *argc = position;
    return tokens;
}

// Command: help
void cmd_help() {
    write(STDOUT_FILENO, "Supported commands: help, echo, prompt, exit\n", 
          strlen("Supported commands: help, echo, prompt, exit\n"));
}

// Command: echo
void cmd_echo(char **args, int argc) {
    for (int i = 1; i < argc; i++) {
        write(STDOUT_FILENO, args[i], strlen(args[i]));
        if (i < argc - 1) {
            write(STDOUT_FILENO, " ", 1);
        }
    }
    write(STDOUT_FILENO, "\n", 1);
}

// Command: prompt
int cmd_prompt(char **args, int argc, char *line, char **current_prompt) {
    if (argc < 2) {
        write(STDERR_FILENO, "Error: bad prompt\n", strlen("Error: bad prompt\n"));
        return 0;
    }
    
    // Find where the prompt text starts in the original line
    char *prompt_start = strstr(line, args[1]);
    if (prompt_start) {
        // Allocate new prompt with ">" suffix
        size_t prompt_len = strlen(prompt_start);
        char *new_prompt = malloc(prompt_len + 2);  // +2 for '>' and '\0'
        if (!new_prompt) {
            write(STDERR_FILENO, "Allocation error\n", strlen("Allocation error\n"));
            return 0;
        }
        strcpy(new_prompt, prompt_start);
        strcat(new_prompt, ">");
        
        free(*current_prompt);
        *current_prompt = new_prompt;
    }
    
    return 0;
}

// Execute command
int execute_command(char **args, int argc, char *line, char **prompt) {
    if (argc == 0) {
        return 0;  // Empty command
    }
    
    if (strcmp(args[0], "exit") == 0) {
        return 1;  // Signal to exit
    } else if (strcmp(args[0], "help") == 0) {
        cmd_help();
    } else if (strcmp(args[0], "echo") == 0) {
        cmd_echo(args, argc);
    } else if (strcmp(args[0], "prompt") == 0) {
        return cmd_prompt(args, argc, line, prompt);
    } else {
        write(STDERR_FILENO, "Error: unknown command\n", strlen("Error: unknown command\n"));
    }
    
    return 0;
}

int main() {
    enableRawMode();	
    write(STDOUT_FILENO, "Welcome to COSC 315 Shell (cosh)\n", 
          strlen("Welcome to COSC 315 Shell (cosh)\n"));  
    
    // Initial prompt
    char *prompt = malloc(strlen("cosh>") + 1);
    strcpy(prompt, "cosh>");
    
    while (1) {
        print_prompt(prompt);
        
        char *line = read_line(prompt);
        
        // Handle EOF (Ctrl-D)
        if (line == NULL) {
            write(STDOUT_FILENO, "\n", 1);
            free(prompt);
            return 0;
        }
        
        // Skip empty lines
        if (strlen(line) == 0) {
            free(line);
            continue;
        }
        
        // Parse the line
        int argc;
        char **args = parse_line(line, &argc);
        
        // Execute command
        int should_exit = execute_command(args, argc, line, &prompt);
        
        free(args);
        free(line);
        
        if (should_exit) {
            free(prompt);
            return 0;
        }
    }
    
    // The end
    free(prompt);
    return 0;
}
