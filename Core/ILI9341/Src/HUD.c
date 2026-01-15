#include "HUD.h"

#include "ILI9341.h"
#include "menu.h"

extern PictureDef iconPic;
extern PictureDef iconPicBits;
extern PictureDef ethernetIconPicBits;

void idleScreenDraw(void)
{
  initMenu();

  ILI9341_FillRectangle(0, 0, ILI9341_WIDTH, ILI9341_HEIGHT, ILI9341_BLACK);

  pictureDrawBits(&iconPicBits, (ILI9341_WIDTH - iconPicBits.width)/2 , (ILI9341_HEIGHT - iconPicBits.height)/2);

  const char *phas = "Phasemeter";
  u16 strWidth = ILI9341_GetStringWidth(phas, Font_16x26);
  u16 strHeight = Font_16x26.height;
  ILI9341_WriteString((ILI9341_WIDTH-strWidth)/2, (ILI9341_HEIGHT-strHeight)/5, phas, Font_16x26, ILI9341_WHITE, ILI9341_BLACK);

  const char *inter = "interferometer";
  strWidth = ILI9341_GetStringWidth(inter, Font_16x26);
  ILI9341_WriteString((ILI9341_WIDTH-strWidth)/2, (ILI9341_HEIGHT-strHeight)*4/5, inter, Font_16x26, ILI9341_WHITE, ILI9341_BLACK);
}

void ethernetScreenDraw(void)
{
  initMenu();

  ILI9341_FillRectangle(0, 0, ILI9341_WIDTH, ILI9341_HEIGHT, ILI9341_BLACK);

  pictureDrawBits(&ethernetIconPicBits, (ILI9341_WIDTH - ethernetIconPicBits.width)/2 , (ILI9341_HEIGHT - ethernetIconPicBits.height)/2);

  const char *phas = "Ethernet";
  u16 strWidth = ILI9341_GetStringWidth(phas, Font_16x26);
  u16 strHeight = Font_16x26.height;
  ILI9341_WriteString((ILI9341_WIDTH-strWidth)/2, (ILI9341_HEIGHT-strHeight)/5, phas, Font_16x26, ILI9341_WHITE, ILI9341_BLACK);

  const char *inter = "connection";
  strWidth = ILI9341_GetStringWidth(inter, Font_16x26);
  ILI9341_WriteString((ILI9341_WIDTH-strWidth)/2, (ILI9341_HEIGHT-strHeight)*4/5, inter, Font_16x26, ILI9341_WHITE, ILI9341_BLACK);

}
