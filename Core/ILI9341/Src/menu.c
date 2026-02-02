#include "menu.h"

#include "usbh_hid.h"
#include "keyboard.h"
#include "ILI9341.h"
#include "phasemeter.h"

extern ScaleValue phasemeterScale;
extern int32_t phasemeterSign;
extern void (*phasemeterFuncPtr)(void);

extern char keysPressed[MAX_KEYS_QUEUE_LEN];
extern uint8_t keysPressedSize;
uint8_t prevKeysPressedSize = 0;

void set_4_2pi_scale(void)   { phasemeterScale = _4_2pi; }   ;
void set_8_2pi_scale(void)   { phasemeterScale = _8_2pi; }   ;
void set_16_2pi_scale(void)  { phasemeterScale = _16_2pi; }  ;
void set_32_2pi_scale(void)  { phasemeterScale = _32_2pi; }  ;
void set_64_2pi_scale(void)  { phasemeterScale = _64_2pi; }  ;
void set_128_2pi_scale(void) { phasemeterScale = _128_2pi; } ;

void setOldAlgorithm(void)  { phasemeterFuncPtr = phasemeterLoopOld ; } ;
void setNewAlgorithm(void)  { phasemeterFuncPtr = phasemeterLoopNew ; } ;
void setFastAlgorithm(void) { phasemeterFuncPtr = phasemeterLoopFast; } ;

void setPositiveSign(void) { phasemeterSign =  1; } ;
void setNegativeSign(void) { phasemeterSign = -1; } ;

MenuItem setAlgorithm[] = {
  {"Old" , setOldAlgorithm , NULL, 0,  true, false},
  {"New" , setNewAlgorithm , NULL, 0,  true, false},
  {"Fast", setFastAlgorithm, NULL, 0,  true, false},
};

MenuItem setScale[] = {
  {"4[2pi]"  , set_4_2pi_scale,   NULL, 0, true, false},
  {"8[2pi]"  , set_8_2pi_scale,   NULL, 0, true, false},
  {"16[2pi]" , set_16_2pi_scale,  NULL, 0, true, false},
  {"32[2pi]" , set_32_2pi_scale,  NULL, 0, true, false},
  {"64[2pi]" , set_64_2pi_scale,  NULL, 0, true, false},
  {"128[2pi]", set_128_2pi_scale, NULL, 0, true, false},
};

MenuItem setSign[] = {
  {"positive"  , setPositiveSign,   NULL, 0, true, false},
  {"negative"  , setNegativeSign,   NULL, 0, true, false},
};

MenuItem rootMenu[] = {
  {"algorithm", NULL, setAlgorithm, 3, false, false},
  {"scale",     NULL, setScale    , 6, false, false},
  {"sign",      NULL, setSign     , 2, false, false},
};

uint8_t isVariable;
uint8_t isSelected;

MenuItem *currMenu = (MenuItem *)rootMenu;
uint32_t currMenuSize = sizeof(rootMenu)/sizeof(rootMenu[0]);

MenuItem *prevMenu[MAX_MENU_DEPTH] = {NULL};
uint32_t prevMenuSize[MAX_MENU_DEPTH] = {0};
uint32_t prevMenuCnt = 0;

uint32_t activeItem = 0;
uint32_t prevActiveItem[MAX_MENU_DEPTH] = {0};
uint32_t prevActiveItemCnt = 0;

static void drawMenuHUD(void)
{
  uint32_t menuWidth  = MENU_BORDER_WIDTH;
  uint32_t menuHeight = MENU_BORDER_HEIGHT;
  uint32_t posX = (ILI9341_WIDTH  - menuWidth)/2;
  uint32_t posY = (ILI9341_HEIGHT - menuHeight)/2;

  ILI9341_FillRectangle(0, 0, ILI9341_WIDTH, ILI9341_HEIGHT, ILI9341_BLACK);
  //DrawRectangle(posX, posY, MENU_BORDER_WIDTH, MENU_BORDER_HEIGHT, WHITE);
  //DrawRectangle(posX + MENU_LINEWIDTH, posY + MENU_LINEWIDTH, MENU_BORDER_WIDTH - 2*MENU_LINEWIDTH, MENU_BORDER_HEIGHT - 2*MENU_LINEWIDTH, BLACK);
  //DrawRectangle(posX + 2*MENU_LINEWIDTH, posY + 2*MENU_LINEWIDTH, MENU_BORDER_WIDTH - 4*MENU_LINEWIDTH, MENU_BORDER_HEIGHT - 4*MENU_LINEWIDTH, WHITE);
  //DrawRectangle(posX + 3*MENU_LINEWIDTH, posY + 3*MENU_LINEWIDTH, MENU_BORDER_WIDTH - 6*MENU_LINEWIDTH, MENU_BORDER_HEIGHT - 6*MENU_LINEWIDTH, BLACK);
}

static inline void drawTextInMenu(const char *text, uint32_t posX, uint32_t posY, FontDef font, uint16_t txtColor, uint16_t bgColor)
{
  uint16_t menuWindowWidth = MENU_WINDOW_WIDTH;
  uint16_t menuWindowHeight = MENU_WINDOW_HEIGHT;
  uint16_t itemPosX = posX + (ILI9341_WIDTH - menuWindowWidth)/2;
  uint16_t itemPosY = posY + (ILI9341_HEIGHT - menuWindowHeight)/2;
  ILI9341_WriteString(itemPosX, itemPosY, text, font, txtColor, bgColor);
}

static inline void drawRectInMenu(uint16_t posX, uint16_t posY, uint16_t width, uint16_t height, uint16_t color)
{
  uint16_t menuWindowWidth = MENU_WINDOW_WIDTH;
  uint16_t menuWindowHeight = MENU_WINDOW_HEIGHT;
  uint16_t rectPosX = posX + (ILI9341_WIDTH - menuWindowWidth)/2;
  uint16_t rectPosY = posY + (ILI9341_HEIGHT - menuWindowHeight)/2;
  ILI9341_FillRectangle(rectPosX, rectPosY, width, height, color);
}

static void drawMenuItems(void)
{
  uint16_t menuWindowWidth = MENU_WINDOW_WIDTH;
  uint16_t menuWindowHeight = MENU_WINDOW_HEIGHT;

  uint16_t vertStep = (menuWindowHeight - currMenuSize*MENU_FONT_HEIGHT) / (currMenuSize + 1);
  for (uint16_t i = 0; i < currMenuSize; i++) {
    uint16_t titleSize = ILI9341_GetStringWidth(currMenu[i].title, Font_16x26);
    uint16_t posX = (menuWindowWidth - titleSize)/2;
    uint16_t posY = MENU_FONT_HEIGHT*i + vertStep*(i+1);

    /* If text is highlighted */
    if (i == activeItem) {
      int boxPosX = posX - 2*HIGHLIGHT_DIST;
      int boxPosY = posY - 2*HIGHLIGHT_DIST;

      drawRectInMenu(boxPosX,                  boxPosY,                  titleSize + 4*HIGHLIGHT_DIST, MENU_FONT_HEIGHT + 4*HIGHLIGHT_DIST, ILI9341_WHITE);
      drawRectInMenu(boxPosX + HIGHLIGHT_DIST, boxPosY + HIGHLIGHT_DIST, titleSize + 2*HIGHLIGHT_DIST, MENU_FONT_HEIGHT + 2*HIGHLIGHT_DIST, ILI9341_BLACK);
    }

    if (currMenu[i].isVariable && currMenu[i].isSelected) {
      drawTextInMenu(currMenu[i].title, posX, posY, Font_16x26, ILI9341_YELLOW, ILI9341_BLACK);
    } else {
      drawTextInMenu(currMenu[i].title, posX, posY, Font_16x26, ILI9341_WHITE, ILI9341_BLACK);
    }

    //printf("menu title %s\n", currMenu[i].title);
  }
}

void drawMenu(void)
{
  drawMenuHUD();
  drawMenuItems();
}

void refreshMenu(void)
{
  refreshKeyboard();
  currMenu = (MenuItem *)rootMenu;
  currMenuSize = sizeof(rootMenu)/sizeof(rootMenu[0]);

  prevMenuCnt = 0;
  activeItem = 0;
  prevActiveItemCnt = 0;

  for (uint32_t i = 0; i < MAX_MENU_DEPTH; i++) {
    prevMenu[i] = NULL;
    prevMenuSize[i] = 0;
    prevActiveItem[i] = 0;
  }
}

static void setYellowMark(MenuItem *menuPtr, uint32_t menuSize, uint32_t itemNumber)
{
  for (uint32_t i = 0; i < menuSize; i++) {
    if (i != itemNumber) {
      menuPtr[i].isSelected = false;
    } else {
      menuPtr[i].isSelected = true;
    }
  }
}

void initMenu(void)
{
  size_t __currMenuSize;
  __currMenuSize = sizeof(setScale)/sizeof(setScale[0]);
  setYellowMark((MenuItem *)setScale, __currMenuSize, (uint32_t)phasemeterScale);

  __currMenuSize = sizeof(setAlgorithm)/sizeof(setAlgorithm[0]);
  if (phasemeterFuncPtr == phasemeterLoopOld) {
    setYellowMark((MenuItem *)setAlgorithm, __currMenuSize, 0);
  } else if (phasemeterFuncPtr == phasemeterLoopNew)  {
    setYellowMark((MenuItem *)setAlgorithm, __currMenuSize, 1);
  } else {
    setYellowMark((MenuItem *)setAlgorithm, __currMenuSize, 2);
  }

  __currMenuSize = sizeof(setSign)/sizeof(setSign[0]);
  if (phasemeterSign == 1) {
    setYellowMark((MenuItem *)setSign, __currMenuSize, 0);
  } else {
    setYellowMark((MenuItem *)setSign, __currMenuSize, 1);
  }
}

void handleMenu(void)
{
  if (keysPressedSize != prevKeysPressedSize) {
    if (keysPressedSize > 0) {
      keysPressedSize--;
      if (keysPressed[keysPressedSize] == KEY_UPARROW && activeItem > 0) {
        activeItem--;
      }
      else if (keysPressed[keysPressedSize] == KEY_DOWNARROW && activeItem < currMenuSize-1) {
        activeItem++;
      }
      else if (keysPressed[keysPressedSize] == KEY_ESCAPE) {
        if (prevMenuCnt == 0) {
          //gameState.mode = GAME_MODE;
          HAL_Delay(100);
        }
        else {
          prevMenuCnt--;
          currMenu = prevMenu[prevMenuCnt];
          prevMenu[prevMenuCnt] == NULL;
          currMenuSize = prevMenuSize[prevMenuCnt];
          activeItem = prevActiveItem[--prevActiveItemCnt];
        }
      }
      else if (keysPressed[keysPressedSize] == KEY_ENTER) {
        if (currMenu[activeItem].action != NULL) {
          currMenu[activeItem].action();
          /* Handle selectable items*/
          if (currMenu[activeItem].isVariable) {
            setYellowMark(currMenu, currMenuSize, activeItem);
          }
        }
        else if (currMenu[activeItem].children != NULL) {
          prevMenu[prevMenuCnt] = currMenu;
          prevMenuSize[prevMenuCnt] = currMenuSize;
          prevMenuCnt++;
          currMenuSize = currMenu[activeItem].child_count;
          currMenu = (MenuItem *)currMenu[activeItem].children;
          prevActiveItem[prevActiveItemCnt++] = activeItem;
          activeItem = 0;
        }
      }

      keysPressed[keysPressedSize] = KEY_NONE;
    }
    prevKeysPressedSize = keysPressedSize;

    drawMenu();
  }
}

