/* includes */
#include "terminal_ui.hh"
#include "canvas.hh"

#include <stdexcept>
#include <unistd.h>
#include <stdlib.h>
#include <termios.h>
#include <ctype.h>
#include <stdio.h>
#include <errno.h>

using namespace std;

/* program specific functions */
void render(const Canvas& canvas) {
//canvas.cells_ is vector of cells
//loop through canvas
if canvas 
}
void get_input() {


}

/* functions referenced from https://viewsourcecode.org/snaptoken/kilo/02.enteringRawMode.html */
/* defines */
#define CTRL_KEY(k) ((k) & 0x1f)

enum editorKey {
    ARROW_LEFT = 1000,
    ARROW_RIGHT,
    ARROW_UP,
    ARROW_DOWN
};

/* data */
struct terminalConfig {
    int cx, cy;
    termios orig_termios;
}
struct terminalConfig E;

/* terminal */
void disableRawMode() {
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios) == -1)
        die("tcsetattr");
}

void enableRawMode() {
    if (tcgetattr(STDIN_FILENO, &orig_termios) == -1)
        die("tcgetattr");
    atexit(disableRawMode);
    struct termios raw = orig_termios;
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP| IXON);
    raw.c_oflag &= ~(OPOST);
    raw.c_cflag |= (CS8);
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG); // | ISIG to disable ctrl-C / ctrl-Z
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 1;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1)
        die("tcsetattr");
}

int editorReadKey() {
    int nread;
    char c;
    while ((nread = read(STDIN_FILENO, &c, 1)) != 1) {
        if (nread == -1 && errno != EAGAIN) die("read");
    }

    if (c == '\x1b') {
        char seq[3];
        if (read(STDIN_FILENO, &seq[0], 1) != 1) return '\x1b';
        if (read(STDIN_FILENO, &seq[1], 1) != 1) return '\x1b';

        if (seq[0] == '[') {
            switch (seq[1]) {
                case 'A': return ARROW_UP;
                case 'B': return ARROW_DOWN;
                case 'C': return ARROW_RIGHT;
                case 'D': return ARROW_LEFT;
            }
        }
        return '\x1b';
    } else {
    return c;
    }
}

/* input */

void editorProcessKeypress() {
    int c = editorReadKey();
    switch (c) {
        case CTRL_KEY('q'):
            write(STDOUT_FILENO, "\x1b[2J", 4);
            write(STDOUT_FILENO, "\x1b[H", 3);
            exit(0);
            break;
        case ARROW_UP: //up
            if (E.cx != 0) {
                E.cy--;
            }
            break;
        case ARROW_DOWN: //down
            if (E.cx != 23) {
                E.cy++;
            }
            break;
        case ARROW_LEFT: //left
            if (E.cx != 0) {
                E.cx--;
            }
            break;
        case ARROW_RIGHT: //right
            if (E.cx != 79) {
                E.cx++;
            }
            break;
        //case arrow: update saved cursor position
        //case space: send space
        //case r: rotate color
    }
}

/* output */
void editorRefreshScreen(const Canvas& canvas) {
    string write_content {};
    size_t write_len {};
    write_content += "\x1b[?25l";
    write_len += 6;
    write_content += "\x1b[2J";
    write_len += 4;
    write_content += "\x1b[H";
    write_len += 3;
    for (size_t i = 0; i < canvas.cells_.size(); i++) {
        Cell cell_ = canvas.cells_[i];
        size_t row_ = cell_.pos_ / 80 + 1;
        size_t col_ = cell_.pos_ % 80 + 1;
        string color_ = cell_.color;
        write_content += "\x1b[" + string(row_) + ";" + string(col_) + "H";
        write_len += 4 + string(row_).size() + string(col_).size();
        write_content += color_;
        //write_len += color escape code size
    }
    write_content += "\x1b[" + string(E.cy + 1) + ";" + string(E.cx + 1) + "H";
    write_len += 4 + string(E.cy + 1).size() + string(E.xy + 1).size();

    write_content += "\x1b[?25h";
    write_len += 6;
    write(STDOUT_FILENO, write_content, write_len);
    // do one write() which writes whole string.

/* init */
void initEditor() {
    E.cx = 0;
    E.cy = 0;
}
int main() {
    enableRawMode();
    while (1) {       
        editorRefreshScreen(); //draw canvas here
        editorProcessKeypress();
    }
    
    return 0;
}
void die(const char *s) {
    write(STDOUT_FILENO, "\x1b[2J", 4);
    write(STDOUT_FILENO, "\x1b[H", 3);
    perror(s);
    exit(1);
}