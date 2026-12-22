/* The screens on the desk's computer (Setup and everything in it, search,
 * your name), in one of three looks: MODERN, plum panels like the rest of the
 * game, MSDOS, blue with double lines, or WIN95, grey with raised buttons. Everything that differs between them is here. */
#ifndef FUNYUN_COMPUTER_H
#define FUNYUN_COMPUTER_H

#include "platform.h"
#include "style.h"

typedef enum { COMPUTER_MODERN, COMPUTER_DOS, COMPUTER_WIN, COMPUTER_STYLES } ComputerStyle;
extern ComputerStyle computer_style;
extern const char *const COMPUTER_NAMES[COMPUTER_STYLES];

typedef struct {
    Color text, quiet, title;  /* words on the screen, less important ones, headings */
    Color picked, value;       /* words on the row you're at; what a setting is now */
    Color input, input_quiet;  /* typed into the bar at the top */
    Color info;                /* words in computer_info */
    Color cursor, chosen;      /* rings round a colour swatch */
    Color backdrop;            /* behind the little characters */
    Color track, thumb;        /* the scroll bar */
} ComputerColors;
const ComputerColors *computer_colors(void);

/* The background and the bar across the top. title NULL: the bar is a box to
 * type in, and the caller draws the words at SCREEN_TEXT_X, computer_text_y. */
void computer_screen(HeadIcon icon, const char *title);
int computer_text_y(void);

/* A framed area behind some rows (MSDOS only: the others need none). */
void computer_window(int x, int y, int w, int h, const char *title);
/* A box of explaining words. */
void computer_info(int x, int y, int w, int h, const char *title);
void computer_row(int x, int y, int w, int h, bool picked);
/* A box you can be in, holding smaller things. */
void computer_group(int x, int y, int w, int h, bool picked);
void computer_key(int x, int y, int w, int h, const char *label, bool on, bool wrong);
/* Where the battery and Wi-Fi go: draws the box and says where it is. */
void computer_status(int w, int h, int *x, int *y);
/* hint_bar in this look. "UP" reads Up/Down. */
void computer_hints(const char *const *pairs);

#endif
