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


int main() {
	
	enableRawMode();		//critical statement -> must be first!
	
	char c = 0;				//variable to hold the character being read
	char buf[64];			//buffer for making string representation of numbers

	//reads raw input character by character until 'q' is pressed
	while (read(STDIN_FILENO, &c, 1) == 1 && c != 'q') 
	{
        // Process the character as needed
        if (iscntrl(c)) 
		{	//is the character is a ctrl character
			//this is the equivalet of printf("ctrl %d\n", c);
            write(STDOUT_FILENO, "ctrl ", strlen("ctrl "));	
			
			//in order to print out the numeric value of a character, it 
			//needs to be converted to a string representatio of the number
			int len = snprintf(buf, sizeof(buf), "%d", (unsigned char)c);	
			write(STDOUT_FILENO, buf, len);			// write the character 	
			
			write(STDOUT_FILENO, "\n", 1);			// write the new line 
        } else 
		{
            //this is the equivalent of printf("%d ('%c')\n", c, c);
			
			//in order to print out the numeric value of a character, it 
			//needs to be converted to a string representatio of the number
			int len = snprintf(buf, sizeof(buf), "%d", (unsigned char)c); 
            write(STDOUT_FILENO, buf, len); 
			
			write(STDOUT_FILENO, " ('", strlen(" ('"));	
			write(STDOUT_FILENO, &c, 1);			// write the character 	
			write(STDOUT_FILENO, "')", strlen("')"));	
			write(STDOUT_FILENO, "\n", 1);			// write the new line 
		}
	}
	return(0);
}
