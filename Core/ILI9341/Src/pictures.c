#include "pictures.h"
#include "icon.h"
#include "ethernetIcon.h"

#include "main.h"
#include "ILI9341.h"

PictureDef iconPicBits = {
  .width  = ICON_WIDTH,
  .height = ICON_HEIGHT,
  .clrs   = icon_data_bits
};

PictureDef ethernetIconPicBits = {
  .width  = ETHERNET_ICON_WIDTH,
  .height = ETHERNET_ICON_HEIGHT,
  .clrs   = ethernet_icon_data_bits
};

PictureDef iconPic = {
  .width  = ICON_WIDTH,
  .height = ICON_HEIGHT,
  .clrs   = icon_data
};

void pictureDrawBits(PictureDef *picObj, u16 x_pos, u16 y_pos)
{
  u16 width  = picObj->width;
  u16 height = picObj->height;

  const u8 *data = picObj->clrs;
  u32 byteIndex = 0;

  for (u16 y = 0; y < height; y++) {
    for (u16 x = 0; x < width; ) {
      u8 byte = data[byteIndex++];

      for (int bit = 7; bit >= 0 && x < width; bit--, x++) {
        u8 pixel = (byte >> bit) & 0x01;

        u16 color;
        if (pixel == 0)
            color = ILI9341_COLOR565(0, 0, 0);
        else
            color = ILI9341_COLOR565(255, 255, 255);

        ILI9341_DrawPixel(x_pos + x, y_pos + y, color);
      }
    }
  }
}

void pictureDraw(PictureDef *picObj, u16 x_pos, u16 y_pos)
{
  u16 width = picObj->width;
  u16 height = picObj->height;
  u16 r, g, b, clr;
  u16 index;
  for (u16 y = 0; y < height; y++){
    for (u16 x = 0; x < width; x++){
      index = (y * width + x) * 3; /* RGB */
      r = picObj->clrs[index];
      g = picObj->clrs[index + 1];
      b = picObj->clrs[index + 2];
      clr = ILI9341_COLOR565(r, g, b);
      ILI9341_DrawPixel(x_pos + x, y_pos + y, clr);
    }
  }
}

//PictureDef* loadPicture(const char *filePath)
//{
//  FILE* file = fopen(filePath, "r");
//
////  if (!file){
////    fprintf(stderr, "error: cannot open file /%s/ \n", filePath);
////    exit(1);
////  }
//
//  int width, height;
//  fscanf(file, "%08X", &width);
//  fscanf(file, "%08X", &height);
//
//  PictureDef *sprite = malloc(sizeof(PictureDef));
////  if (!sprite){
////    fprintf(stderr, "error: cannot allocate memory for sprite /%s/ \n", filePath);
////    exit(1);
////  }
//
//  sprite->width = width;
//  sprite->height = height;
//  sprite->clrs = malloc(width * height * sizeof(clrDef));
//
////  if ( !(sprite->clrs) ){
////    fprintf(stderr, "error: cannot allocate memory for sprite pixels /%s/ \n", filePath);
////    exit(1);
////  }
//
//  for (int y = 0; y < height; y++){
//    for (int x = 0; x < width; x++){
//      fscanf(file, "%02hhX", &(sprite->clrs[y * width + x].r));
//      fscanf(file, "%02hhX", &(sprite->clrs[y * width + x].g));
//      fscanf(file, "%02hhX", &(sprite->clrs[y * width + x].b));
//      fscanf(file, "%02hhX", &(sprite->clrs[y * width + x].a));
//    }
//  }
//  fclose(file);
//
//  return sprite;
//}
