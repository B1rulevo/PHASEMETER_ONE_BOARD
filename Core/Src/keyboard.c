#include "keyboard.h"

#include "usbh_hid.h"

char keysPressed[MAX_KEYS_QUEUE_LEN] = {KEY_NONE};
uint8_t keysPressedSize = 0;

//void HAL_HCD_ConnectCallback(HCD_HandleTypeDef *hpcd)
//{
//  __NOP();
//}
//
//void HAL_HCD_DisconnectCallback(HCD_HandleTypeDef *hpcd)
//{
//  __NOP();
//}

//void USBH_HID_EventCallback(USBH_HandleTypeDef *phost)
//{
//  HID_KEYBD_Info_TypeDef *k_pinfo;
//  k_pinfo = USBH_HID_GetKeybdInfo(phost);
//
//  if (k_pinfo != NULL) {
//    char key = USBH_HID_GetASCIICode(k_pinfo);
//    if (key != 0) {
//      keysPressed[keysPressedSize++] = key;
//      printf("Key pressed: %c\n", key);
//    }
//  }
//}

void refreshKeyboard(void)
{
  keysPressedSize = 0;
  for (int i = 0; i < MAX_KEYS_QUEUE_LEN; i++) {
    keysPressed[i] = KEY_NONE;
  }
}

void USBH_HID_EventCallback(USBH_HandleTypeDef *phost)
{
  HID_KEYBD_Info_TypeDef *k_pinfo;
  k_pinfo = USBH_HID_GetKeybdInfo(phost);

  if (k_pinfo == NULL) return;

  /* Проверяем все 6 возможных клавиш */
  for (uint8_t i = 0; i < 6; i++) {
    uint8_t code = k_pinfo->keys[i];
    if (code == 0)
        continue;

    switch (code) {
      case 0x28:  // Enter
        printf("Enter pressed\n");
        keysPressed[keysPressedSize++] = code;
        break;
      case 0x29:  // Escape
        printf("Escape pressed\n");
        keysPressed[keysPressedSize++] = code;
        break;
      case 0x52:  // Up
        keysPressed[keysPressedSize++] = code;
        printf("Arrow Up\n");
        break;
      case 0x51:  // Down
        keysPressed[keysPressedSize++] = code;
        printf("Arrow Down\n");
        break;
      case 0x50:  // Left
        keysPressed[keysPressedSize++] = code;
        printf("Arrow Left\n");
        break;
      case 0x4F:  // Right
        keysPressed[keysPressedSize++] = code;
        printf("Arrow Right\n");
        break;

      default:
      {
        /* Остальные клавиши → ASCII, если есть */
        char ascii = USBH_HID_GetASCIICode(k_pinfo);
        if (ascii > 0) {
          keysPressed[keysPressedSize++] = ascii;
          printf("Key: %c\n", ascii);
        }
      }
    }
  }
}
