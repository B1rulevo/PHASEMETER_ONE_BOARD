#ifndef INC_PICTURES_H_
#define INC_PICTURES_H_

#include "main.h"

typedef struct{
  u16 width;
  u16 height;
  const u8 *clrs;
} PictureDef;

void pictureDrawBits(PictureDef *picObj, u16 x_pos, u16 y_pos);
void pictureDraw(PictureDef *picObj, u16 x_pos, u16 y_pos);

#endif /* INC_PICTURES_H_ */
