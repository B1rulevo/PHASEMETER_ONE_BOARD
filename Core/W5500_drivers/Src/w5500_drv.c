#include "w5500_drv.h"

#include "phasemeter.h"
#include "stm32h7xx_it.h"
#include "tim.h"
#include "main.h"
#include "HUD.h"


#include <stdio.h>

w5500_pck buff_pck;

extern u8 chip_id;

extern SPI_HandleTypeDef hspi1;
extern SPI_HandleTypeDef hspi4;
//
//extern DEV_GEN_State dev_state;
//
//extern u16 rx_len;
//
//extern Sensitivity_state sens;
//extern u16 disc_freq;
//extern u32 data_size;
//extern u8 time_wnd;
//extern u8 data[DATA_SZ_DEFAULT];
extern volatile InterruptType int_fl;

extern ScaleValue phasemeterScale;
extern int32_t phasemeterSign;
extern void (*phasemeterFuncPtr)(void);

W5500_SocketStatus socket_state = SOCK_CLOSED;
u16 bt_avail;

SocketError sock_err = SOCKERR_NOERR;
i32 bytes_writ = 0;

extern volatile u8 lan_state;

extern uint16_t sock_is_sending; //FIXME

uint8_t test_data[512]; //FIXME

int32_t state_recv;
uint8_t reqnr;
uint8_t rIP[4];

wiz_NetInfo gWIZNETINFO = { .mac  = {0x00, 0x08, 0xdc, 0xab, 0xcd, 0xef},
                            .ip   = {172, 168,  10,   2}, /* 172.168.10.2 */
                            .sn   = {255, 255, 255,   0},
                            .gw   = {172, 168,  10,   1},
                            .dns  = {8, 8, 8, 8},
                            .dhcp = NETINFO_STATIC };

static w5500_dma_ctx_t w5500_dma;

//void testLoop() // FIXME
//{
//  w5500_tx_write_dma(TCP_SOCKET, test_data, 512);
//  HAL_Delay(1000);
//}

static inline void W5500_Select(void)
{
  HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_RESET);
}

static inline void W5500_Unselect(void)
{
  HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_SET);
}

static inline void W5500_ReadBuff(uint8_t* buff, uint16_t len)
{
  HAL_SPI_Receive(&hspi1, buff, len, 100);
}

static inline void W5500_WriteBuff(uint8_t* buff, uint16_t len)
{
  HAL_SPI_Transmit(&hspi1, buff, len, 100);
//  uint32_t timeout = 0;
//  HAL_StatusTypeDef res = HAL_ERROR;
//  while (res != HAL_OK && timeout < 10) {
//    GPIO_PinState pinState = HAL_GPIO_ReadPin(SPI1_INT_GPIO_Port, SPI1_INT_Pin);
//    res = HAL_SPI_Transmit(&hspi1, buff, len, 100); //HAL_MAX_DELAY //    res =
//    /* дождаться конца транзакции */
////    while (!(SPI1->SR & SPI_SR_EOT));
//
//    /* ОБЯЗАТЕЛЬНО сбросить TSIZE */
////    SPI1->CR2 &= ~SPI_CR2_TSIZE_Msk;
//    if (res != HAL_OK) {
//      __HAL_SPI_DISABLE(&hspi1);
//
//      RCC->APB2RSTR |= RCC_APB2RSTR_SPI1RST;
//      RCC->APB2RSTR &= ~RCC_APB2RSTR_SPI1RST;
//
//      SPI1->IFCR = 0xFFFFFFFF;   // очистка ВСЕХ флагов
//      SPI1->CR1  = 0;
//      SPI1->CR2  = 0;
//
//      __HAL_SPI_ENABLE(&hspi1);
//
//      HAL_SPI_DeInit(&hspi1);
//      HAL_SPI_Init(&hspi1);
//      timeout++;
//    }
//  }
}

static inline uint8_t W5500_ReadByte(void)
{
  uint8_t byte;
  W5500_ReadBuff(&byte, sizeof(byte));
  return byte;
}

static inline void W5500_WriteByte(uint8_t byte)
{
  W5500_WriteBuff(&byte, sizeof(byte));
}

void W5500_InitInterrupts(uint8_t s)
{
  /* Clear all flags */
  WIZCHIP_WRITE(IR, 0xFF);
//  for(uint8_t s = 0; s < 8; s++)
  WIZCHIP_WRITE(Sn_IR(s), 0xFF);

  /* Enable interrupts for all sockets */
  wizchip_setinterruptmask(IK_SOCK_0);

  /* Enable socket interrupts */
  setSn_IMR(s, Sn_IR_CON | Sn_IR_RECV | Sn_IR_DISCON | Sn_IR_TIMEOUT); // | Sn_IR_RECV | Sn_IR_DISCON | Sn_IR_SENDOK
}

void W5500_init(void)
{
  uint8_t rx_tx_buff_sizes[] = {2, 2, 2, 2, 2, 2, 2, 2};
  wiz_NetInfo myInfo;

  reg_wizchip_cs_cbfunc(W5500_Select, W5500_Unselect);
  reg_wizchip_spi_cbfunc(W5500_ReadByte, W5500_WriteByte);
  reg_wizchip_spiburst_cbfunc(W5500_ReadBuff, W5500_WriteBuff);

  wizchip_sw_reset();
  HAL_Delay(10);

  wizchip_init(rx_tx_buff_sizes, rx_tx_buff_sizes);

  wizchip_setnetinfo(&gWIZNETINFO);

  wizchip_getnetinfo(&myInfo);

  ctlnetwork(CN_SET_NETINFO, (void*) &gWIZNETINFO);
  HAL_Delay(1000);

  /* Init interrupts */
  W5500_InitInterrupts(0);
  /* FIXME! */

  InterruptType buf_int_fl = int_fl;  /* Save flag state */

  while (socket_state != SOCK_LISTEN) {
    W5500_poll_IT();
  }

  /* During socket init int_fl -> NONE_INTERRUPT */
  if (buf_int_fl == KEYBOARD_INTERRUPT) {
    int_fl = KEYBOARD_INTERRUPT;
  }
}

W5500_RequestResult W5500_poll_IT(void)
{
  uint16_t size;
  uint8_t sr = getSn_SR(TCP_SOCKET);
  uint8_t ir = getSn_IR(TCP_SOCKET);

  /* Handling socket interrupts */

  if (ir & Sn_IR_CON) {
    setSn_IR(TCP_SOCKET, Sn_IR_CON);
    int_fl = ETH_CONN_INTERRUPT;
    printf("TCP connected\n");
  }

  if (ir & Sn_IR_DISCON) {
    setSn_IR(TCP_SOCKET, Sn_IR_DISCON);
  }

  if (ir & Sn_IR_RECV) {
    setSn_IR(TCP_SOCKET, Sn_IR_RECV);
  }

  if (ir & Sn_IR_SENDOK) {
    setSn_IR(TCP_SOCKET, Sn_IR_SENDOK);
    sock_is_sending &= ~(1 << TCP_SOCKET);
  }

  if (ir & Sn_IR_TIMEOUT) {
    setSn_IR(TCP_SOCKET, Sn_IR_TIMEOUT);
  }

  for (int s = 0; s < 8; s++) {
    uint8_t sir = getSn_SR(s); //getSn_IR
    if (sir) {
      setSn_IR(s, sir);
    }
  }

  /* FSM socket */

  switch (sr) {

    case SOCK_INIT:
    listen(TCP_SOCKET);
    printf("Socket listen\n");
    socket_state = SOCK_LISTEN;
    break;

    case SOCK_LISTEN:
    socket_state = SOCK_LISTEN;
    break;

    case SOCK_ESTABLISHED:
      size = getSn_RX_RSR(TCP_SOCKET);
      socket_state = SOCK_ESTABLISHED;
      if (size > 0) {
        bt_avail = size;
        printf("TCP packet received\n");
        w5500_recv_pck(size, &sock_err, &bytes_writ);
        return 1;   // данные готовы
      }
      break;

    case SOCK_CLOSE_WAIT:
    disconnect(TCP_SOCKET);
    socket_state = SOCK_CLOSED;
    break;

    case SOCK_FIN_WAIT:
    case SOCK_CLOSING:
    case SOCK_LAST_ACK:
      /* ждём завершения TCP */
      break;

    case SOCK_TIME_WAIT:
      /* W5500 сам выйдет в CLOSED */
      //disconnect(TCP_SOCKET);
      socket_state = SOCK_CLOSED;
      break;

    case SOCK_CLOSED:
      socket(TCP_SOCKET, Sn_MR_TCP, TCP_PORT, 0x00);
      int_fl = NONE_INTERRUPT;
      printf("TCP disconnected\n");
      socket_state = SOCK_INIT;
      break;

    default:
      break;
  }
  return 0;
}

void W5500_WaitForConnection(void)
{
  while (HAL_GPIO_ReadPin(SPI1_INT_GPIO_Port, SPI1_INT_Pin) == GPIO_PIN_RESET) {
    W5500_poll_IT();
  }
}

static void w5500_send_cmd(w5500_pck *pck, u32 cmd_type, u32 pck_num, u32 dev_id, u32 dat)
{
  pck->pck_num  = pck_num;
  pck->cmd_type = cmd_type;
  pck->data_sz  = 0;
  pck->dev_id   = dev_id;
  memcpy(pck->data, &dat, sizeof(LAN_CMD_SZ));
  if (!(sock_is_sending & (1 << TCP_SOCKET))) {
    send(TCP_SOCKET, (u8 *)pck, sizeof(w5500_pck));
  }
}

static void send_sett(w5500_pck *pck)
{
  pck->pck_num++;
  SETTINGS_Cmd cmd_sett;
  cmd_sett = pck->data[0];

  switch (cmd_sett) {
    case ALGORITHM_GET:
      if (phasemeterFuncPtr == phasemeterLoopOld) {
        pck->data[3] = ALGORITHM_OLD;
      } else if (phasemeterFuncPtr == phasemeterLoopNew){
        pck->data[3] = ALGORITHM_NEW;
      } else {
        pck->data[3] = ALGORITHM_FAST;
      }
      break;
    case SCALE_GET:
      pck->data[3] = (uint8_t)phasemeterScale;
      break;
    case SIGN_GET:
      if (phasemeterSign == 1) {
        pck->data[3] = POSITIVE_SIGN;
      } else {
        pck->data[3] = NEGATIVE_SIGN;
      }
      break;

    default:
      __NOP();
  }

  if (!(sock_is_sending & (1 << TCP_SOCKET))) {
    send(TCP_SOCKET, (u8 *)pck, sizeof(w5500_pck));
  }

}

/* Change settings value on the master device and send to the slaves */
static void change_sett(w5500_pck *pck)
{
  SETTINGS_Cmd cmd_sett;
  W5500_cmd_typedef res_cmd = LAN_SETT_ACK;

  cmd_sett = pck->data[0];
  switch (cmd_sett) {
    case ALGORITHM_SET:
      uint8_t algorithm = pck->data[3];
      if (algorithm == ALGORITHM_OLD) {
        phasemeterFuncPtr = phasemeterLoopOld;
      } else if (algorithm == ALGORITHM_NEW) {
        phasemeterFuncPtr = phasemeterLoopNew;
      } else {
        phasemeterFuncPtr = phasemeterLoopFast;
      }
      break;

    case SCALE_SET:
      phasemeterScale = (ScaleValue)(pck->data[3]);
      break;

    case SIGN_SET:
      Sign_sett sign_sett = (Sign_sett)(pck->data[3]);
      if (sign_sett == POSITIVE_SIGN) {
        phasemeterSign = 1;
      } else if (sign_sett == NEGATIVE_SIGN) {
        phasemeterSign = -1;
      }
      break;

    default:
      __NOP();
  }

  w5500_send_cmd(pck, res_cmd, 0, 0, 0);
  __NOP();
}


/* Handle with the packet received from PC */
static void w5500_hand_pck(w5500_pck *pck, u16 sz)
{
  switch (pck->cmd_type) {
//    case LAN_TRANS_START:
//      HAL_Delay(100);
//      w5500_trans_data(pck);
//      dev_state = IDLE;
//      HAL_TIM_Base_Start_IT(&REQ_TIM);
//      break;
//
//    case LAN_DEVS_INFO:
//      get_devs(devices, chip_id);
//      w5500_send_devs(pck);
//      break;
//
//    case LAN_SND_STAT:
//      change_state(pck);
//      break;
//
//    case LAN_REQ_STAT:
//      w5500_send_cmd(pck, LAN_ANS_STAT, 0, 0, (u32)dev_state);
//      break;
//
    case LAN_SETT_SET:
      change_sett(pck);
      break;

    case LAN_SETT_GET:
      send_sett(pck);
      break;

    default:
      __NOP();
      break;
  }
}

/* Receive a packet from PC */
void w5500_recv_pck(u16 dat_sz, SocketError *sock_err, i32 *bytes_writ)
{
  u32 res;
  res = recv(TCP_SOCKET, (u8*)&buff_pck, dat_sz);
  if(res < 0){
    *sock_err = res;
  }
  else if(res > 0){
    *bytes_writ = res;
    *sock_err = SOCKERR_NOERR;
  }
  if(*bytes_writ > 0){
    w5500_hand_pck(&buff_pck, dat_sz);
  }
}

void w5500_endOfTransmission()
{
  setSn_TX_WR(
      w5500_dma.sn,
      (uint16_t)(w5500_dma.tx_wr + w5500_dma.len)
  );

  setSn_CR(w5500_dma.sn, Sn_CR_SEND);
  while (getSn_CR(w5500_dma.sn));

  w5500_dma.busy = 0;
}
