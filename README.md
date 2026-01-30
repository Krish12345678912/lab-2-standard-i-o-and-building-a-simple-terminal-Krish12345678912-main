[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/Wnw6_KfP)
# Lab 2 - Standard I/O and Building a Simple Server-Based Terminal 

In this assignment, you will work toward understanding how programs interact with standard input and output streams provided by the operating system. You will build a small interactive **terminal** interface that reads user input character-by-character, displays a prompt, supports basic line editing, and parses user commands.

While this lab may feel like a programming exercise, it directly connects to core operating-system responsibilities. Standard input, output, and error streams are abstractions provided by the OS to unify access to devices such as keyboards, terminals, files, and pipes. When your program reads from stdin or writes to stdout or stderr, it is invoking OS-managed file descriptors and relying on the kernel to safely multiplex access to shared I/O resources.

This lab also introduces the idea of a command-processing loop, a fundamental structure used by shells and many system services. The skills practiced here—buffer management, parsing, and defensive handling of user input—will be revisited later when we study processes, system calls, and inter-process communication. 

For this lab going forward, we will be moving onto an online Linux server cosc315.ok.ubc.ca.  This server is available either through the UBC secure wireless network or using the UBC Okanagan vpn (see: https://ubc.service-now.com/kb_view.do?sysparm_article=KB0016157).   Please note that if you are connecting remotely, make sure you connect to myvpn.ok.ubc.ca. 

### Connecting To cosc315.ok.ubc.ca

For this lab, we will be working directly on cosc315.ok.ubc.ca (make sure you are on a lab machine, connected to UBC secure wireless or connected to myvpn.ok.ubc.ca.  The server is accessed remotely using SSH (Secure Shell). SSH allows you to securely log in to a remote Linux machine and work at its command line as if you were physically present. 

## What Is SSH?
SSH is a network protocol used to securely access remote machines over an encrypted connection. From an operating-systems perspective, SSH demonstrates:
- Remote process creation
- Secure terminal I/O
- Network-based access to a shared multi-user system
When you connect via SSH, the remote machine allocates a shell process for you and connects its stdin, stdout, and stderr to your local terminal over the network.

### Prerequisites

Before connecting, make sure you have:
- Your UBC CWL username
- Your CWL password
- Internet access (the UBC VPN may be required when off campus)
- An SSH client installed on your system

#### Connecting from macOS or Linux

macOS and Linux systems include SSH by default.
1. Open a terminal
2. Run: ``` ssh <CWL_username>@cosc315.ok.ubc.ca ``` (for example: ```ssh rpaulson@cosc315.ok.ubc.ca```)
3. Enter your CWL password when prompted (Characters will not appear as you type — this is normal) and hit return.

#### Connecting from Windows

Recent versions of Windows (Windows 10 and newer) include a built-in SSH client.
1. Open Windows Terminal (command prompt) or PowerShell
2. Run: ``` ssh <CWL_username>@cosc315.ok.ubc.ca ``` (for example: ```ssh rpaulson@cosc315.ok.ubc.ca```)
3. Enter your CWL password when prompted (Characters will not appear as you type — this is normal) and hit return.

If this works, then no additional software is required.  If it doesn't PuTTY can be used which is popular graphical SSH client for Windows.  It can be downloaded from  https://www.putty.org.  When you are connecting with PuTTY, the hostname is ```cosc315.ok.ubc.ca```, the port number is 22 and the connection type needs to be **SSH**.   You will be prompted to enter your CWL username and password to complete the connection

### First-Time Connection Warning

On your first connection, you may see a message like:
```
The authenticity of host 'cosc315.ok.ubc.ca' can't be established.
ECDSA key fingerprint is SHA256:...
Are you sure you want to continue connecting (yes/no)?
```
Type ```yes``` and press enter. 
This is expected and allows your system to recognize the server in future connections.

### After Logging In
Once connected successfully, you should see:
- A Linux shell prompt
- Your home directory on the COSC 315 server

You can verify your environment with:
```
whoami            #returns your username
pwd               #returns your present working directory
ls                #directory listing
```

### Disconnecting 
To disconnect from the server type ```exit``` and the command prompt and hit enter or use ctrl-D to disconnect. 

### SSH and Standard I/O 
When connected via SSH:
- Your local keyboard becomes stdin for a remote shell
- The remote shell’s stdout and stderr are sent back to your terminal
- Programs run remotely behave exactly like local programs with respect to stdin, stdout, and stderr
- When you disconnect, any process running in the foreground is terminated

## Notes on Shared Systems 

The COSC 315 server is used by many students simultaneously. From an operating-systems perspective, this means:
- Multiple users are logged in at the same time
- Multiple processes from different users are executing concurrently
- The OS is responsible for isolating processes, managing memory, and multiplexing I/O

Your programs must behave correctly in this shared environment.

| Item | Description |
| --- | --- |
| *Assignment* | Work will be done individually.  This lab will be used as a foundation for lab 3 |
| *Submission* | All submissions will be done via GitHub Classroom.   Only submit your .c files (terminal.c) in your repo.  Once your code is pushed back upstream, please make sure that you ***also*** submit your repo link to the assignment in Canvas.|
| *Due Date* | Electronic submission Friday, 30th, 2026 – end of day (23:59). You will need to commit your code to your local repository for the assignment and push it upstream to GitHub Classroom by this time. |

## Getting Started

To begin, clone your assignment to your home directory on the server and make sure your are at the command prompt inside your assignment folder.  

```
# Build and test your starter code
gcc terminal.c -o terminal
./terminal          # this should do nothing
```
### Overview of the Task

You will write one C program that behaves like a very small terminal:
1.	Prints a prompt to stdout
2.	Reads input from the keyboard (standard in) one character at a time using ```read()```
3.	write characters and messaged to the terminal (standard out) using ```write()```
4.	Maintains an internal input buffer 
5.	Allows the user to edit input using backspace
6.	Parses the completed line into a command and arguments
7.	Executes a small set of built-in commands

This program will **run entirely in a terminal over SSH**.  The following is a walkthrough of how you shell needs to perform.   In the starter code (`terminal.c), there is a compiled version that you can run on your server (run as ```./sample```) that you can interact with to get a better understanding of what needs to happen. 

```
Welcome to COSC 315 Shell (cosh)
cosh>invalid     
Error: unknown command
cosh>help
Supported commands: help, echo, prompt, exit
cosh>echo this is a    message 
this is a message
cosh>prompt
Error: bad prompt
cosh>prompt a new hope
a new hope>exit
```

**Hints**
- Always leave space for a null terminator in your buffer
- Treat backspace as a special input character
- Test your program over SSH,
- Keep functions small and well-defined
  
#### Reading and Writing with Low-Level Calls
In this lab, you will interact with standard input and output using the `read()` and `write()` system-call interfaces rather than higher-level C library functions such as `scanf()` or `printf()`.

At the operating-system level, all input and output is treated uniformly as reading from and writing to files. The keyboard, terminal, pipes, and network connections are all represented by file descriptors managed by the kernel. The functions `read()` and `write()` are the primary mechanisms by which user programs request I/O services from the operating system.  When you call `read()` or `write()`, your program transitions from user mode to kernel mode, where the operating system performs the requested operation on your behalf. This makes these calls a direct and concrete example of how user programs interact with the kernel.

Functions like `scanf()` and `printf()` are part of the C standard library, not the operating system. While convenient, they:
- Perform their own buffering internally
- Hide how many bytes are actually read or written
- Make it difficult to reason about character-by-character input

In contrast, `read()` and `write()`:
- Operate directly on file descriptors
- Transfer a known number of bytes
- Return explicit status values
- Map closely to OS-level I/O behavior

For a lab focused on terminal input, buffering, and parsing, `read()` and `write()` provide much finer control and transparency.  In the starter code for the lab, code has been provided for you to allow for raw character input and output. 

**File Descriptor (FD)**: In Unix/Linux systems, the operating system manages access to input/output resources (like files, pipes, and the terminal) using integer identifiers called file descriptors.  The `<unistd.h>` header file contains preprocessor macro for **STDIN_FILENO**, **STDOUT_FILENO** and **STDERR_FILENO**.  Note that there are for use with low-level system calls like `read()` and `write()`.  **STDOUT_FILENO** is the number assigned to the standard output stream when a program starts.

**Standard Streams**: When a program begins execution, three standard streams are automatically opened by the operating system:
- **STDIN_FILENO** (value 0): Standard input.
- **STDOUT_FILENO** (value 1): Standard output (for normal program output).
- **STDERR_FILENO** (value 2): Standard error (for error messages).

**Difference from stdin and stdout**: It is important not to confuse **STDOUT_FILENO** with **stdout**.  **STDOUT_FILENO** is an int (integer) used with low-level system calls whereas
**stdout** is a `FILE*` (file pointer) used with higher-level, buffered standard I/O library functions like `fprintf()` and `printf()`, defined in `<stdio.h>`. 

***In this lab, you must do all of your input and output using `read()` and `write()`.***  

#### Understanding Character Inputs

To help you understand the raw character stream, have a look at `in_out.c` (make sure to build and run it).  This code reads input from standard input one character at a time using `read()` and processes each character as it is typed. For every character received, it prints the numeric ASCII value of that character. If the character is a control character (such as newline, backspace, or other non-printable input), the program labels it as a control character and prints only its numeric value. If the character is printable, the program prints both its numeric ASCII value and the character itself. Output is written directly to standard output using `write()`, with numeric values converted to strings using `snprintf()` (this is needed at the terminal is based on ASCII characters so if you want to print out the numeric value of a character, you need to make the string representation of the number. The loop continues until the user types the character q, at which point the program exits.  

```
116 ('t')
104 ('h')
111 ('o')
112 ('p')
ctrl 10                #this is the return key being pressed
ctrl 10
ctrl 10
```

This will give you a foundation as to how characters are read and processed.   Try things like the delete, backspace (if you have one), ESC key, up arrow, down arrow, etc to understand what is happening (arrows actually send three characters when pressed with the first being a control character).   Your terminal will need to properly handle delete and backspace but will need to be able to ignore other inputs and only focus on a basic set of inputs. 

#### Key Bindings 

Below is a table of important binding that will help you, along with some information on the arrow keys. 

| Key | ASCII | Meaning |
| --- | ----- | ------- |
| `\b` | 0x08 | Backspace |
| DEL | 0x7f | Delete (input) |
| '\n' | 0x0a | New line |
| `\r` | 0x0d | Carriage return |
| ^C | 0x03 | SIGINT |
| ^D | 0x04 | EOT (end of transmission/data) |

Arrow keys do not have a single ASCII value, but sends a multi-byte escape sequence when pressed (3 bytes).  ASCII is 7-bit (which is what we are using) and only defines:
- Printable characters
- Control characters (^C, ^D, etc.)
Arrow keys are terminal control sequences, not ASCII characters and are defined by terminal protocols (VT100 / ANSI).

**How arrow keys arrive in your program**

If you read character-by-character from stdin:
1. You first receive 0x1b (ESC)
2. Then 0x5b ([)
3. Then 0x41 (A) for Up Arrow

| Key | Sequence | C string |
| --- | -------- | -------- |
| Up | ESC [ A | "\x1b[A" |
| Down | ESC [ B | "\x1b[B" \|
| Right | ESC [ C | "\x1b[C" |
| Left | ESC [ D | "\x1b[D" 

For this lab, you do not need to support arrow keys but handle them appropriately so as to not corrupt your buffer. 

## Rubric

The assignment will be marked as follows:

| Rubric | Score |
| --- | --- |
| *Q1* | |
| Character-by-character input using stdin | /4 |
| Correct backspace handling (no underflow) | /4 |
| Buffer overflow protection | /2 |
| --- | /10 |
| *Q2* | |
| Prompt formatting and display | /6 |
| Correct use of stdout vs stderr | /2 |
| --- | /8 |
| *Q3* | |
| Input parsing and tokenization | /4 |
| Handling empty and malformed input | /4 |
| --- | /8 |
| *Q4* | |
| Built-in commands (help (1), echo (1), prompt (2), exit(1), ^d (1) | /6 |
| --- | /6 |
| Total | /32 |

## Q1: Reading and Editing Input from Standard In

Write C code that reads user input character-by-character using `read()` from standard in and store the characters as a null-terminated string in memory (really an array of `chars` with `\0` (null) as the last character).   

### Requirements:
- Start with a character buffer of 128 bytes (if more that 128 characters are entered, you will need to `realloc` to handle the additional characters)
- Characters typed by the user must be appended to the buffer 
- When the user presses Enter, the line is complete and ready for parsing (`\n` or EOF)
- If the buffer is full, `realloc` your buffer to handle additional characters
- The program must not crash or overwrite memory
- MUST use `read()`, `write()`
- MUST be able to handle ^d, and backspace
- Exclude arrow keys, control characters (other than ^d) from your input and don't include CR in in your buffer
  
***HINT:*** maintain a counter (index) that is incremented when a ***VALID*** character is entered and stored in the array. 

### Backspace Handling

Your program must correctly handle backspace input sent by the terminal.
It must support both:
 - `\b` (ASCII backspace)
 - 0x7f (DEL, commonly sent by SSH terminals)
- If the buffer is empty, backspace does nothing
- If the buffer contains characters, remove the last character
- The buffer index must never become negative (no underflow) (and overwrite the prompt
- The terminal display should update appropriately when characters are erased (meaning that if there is a character on the terminal, it should be erased and the cursor moved back); you print cursor-control characters, not a delete instruction
- **Caution:** This is a bit more tricky that it first appears and involves a couple of operations.  

## Q2: Prompts and Output Streams

Your program must display a clear prompt before reading input, for example:

```
cosh> 
```
### Requirements
- The prompt must be printed to stdout (see example)
- Normal program output must go to stdout
- Error messages must go to stderr
- Correct stream usage will be explicitly tested
- When deleting characters, the prompt should never be erased
- The prompt will appear at the start of each valid shell command (ie when you run a command and after it completes, the shell prompt will appear at the start of a new line).
  
## Q3: Parsing Input into Commands

After the user presses Enter:
- Split the input line into tokens separated by whitespace
- The first token is the command name
- Remaining tokens are arguments (could be many)
- Leading, trailing, and repeated spaces must be handled correctly
- Empty input lines should simply re-display the prompt

You do not need to support:
- Quoted strings
- Escape characters (other than ^d)
- Pipes or redirection

***HINT:*** `<string.h>` has some great **string tokenization** functionality (google it) as this will help you (remember that here the delimiter is a space character).

## Q4: Built-in Commands

Implement the following built-in commands within your program:

**help**
Print a short help message describing supported commands.

**echo <args...>**
Print the arguments back to stdout, separated by single spaces.
```
cosh> echo hello    world
hello world
```
**prompt <new_prompt>**
Change the prompt string for future input.
- If no argument is provided, print a usage message to stderr (standard error)
- this is a bit more tricky as it will require some reallocation of memory and copying of the token (tokens disappear)
- the prompt could be multiple words with spaces (***hint:*** you might need to use a different delimiter)
```
cosh>prompt a new hope
a new hope>
```

**exit**
Exit the program cleanly with exit status 0 (`return 0`).

**Unknown Commands**
If the command is not recognized, print an error message to stderr.

**Handling EOF (Ctrl-D)**

If `read()` returns 4 (EOT):
- The program should exit cleanly
- Optionally print a newline before exiting

This commonly occurs when the user presses Ctrl-D in the terminal.





