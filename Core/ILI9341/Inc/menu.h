#ifndef ILI9341_INC_MENU_H_
#define ILI9341_INC_MENU_H_

#include "stdint.h"
#include "stddef.h"
#include "stdbool.h"

#define MENU_BORDER_WIDTH    ILI9341_WIDTH  - ILI9341_WIDTH/10
#define MENU_BORDER_HEIGHT   ILI9341_HEIGHT - ILI9341_HEIGHT/10

#define MENU_LINEWIDTH       5

#define MENU_WINDOW_WIDTH    MENU_BORDER_WIDTH  - 6*MENU_LINEWIDTH
#define MENU_WINDOW_HEIGHT   MENU_BORDER_HEIGHT - 6*MENU_LINEWIDTH

#define MENU_FONT_WIDTH      16
#define MENU_FONT_HEIGHT     26
#define HIGHLIGHT_DIST       4
#define BASE_KEYBOARD_DELAY  6
#define MAX_MENU_DEPTH       5

typedef struct MenuItem {
    const char *title;
    void (*action)(void);
    const struct MenuItem *children;
    uint32_t child_count;
    bool isVariable;
    bool isSelected;
} MenuItem;

extern MenuItem test1Menu[];
extern MenuItem test2Menu[];
extern MenuItem rootMenu[];

void drawMenu(void);
void refreshMenu(void);

void initMenu(void);
void handleMenu(void);

#endif /* ILI9341_INC_MENU_H_ */
