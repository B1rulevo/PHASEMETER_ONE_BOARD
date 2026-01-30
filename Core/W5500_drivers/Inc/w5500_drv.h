
#ifndef INC_W5500_DRV_H_
#define INC_W5500_DRV_H_

#include "socket.h"
#include "spi.h"

#include <stdlib.h>
#include <string.h>

#define TCP_SOCKET 0
#define TCP_PORT 8081

#define W5500_MSG_LEN 128

#define LAN_CMD_SZ 4
#define LAN_DAT_SZ 512

typedef enum {
  NO_DATA_AVAILABLE  = 0x00,
  DATA_AVAILABLE     = 0x01
} W5500_RequestResult;

typedef enum {
  LAN_TRANS_START = 0,  /* Data transmission start */
  LAN_DATA_SZ     = 1,  /* Data size request */
  LAN_CHUNK_SEND  = 2,  /* Chunk data from slave */
  LAN_CHUNK_ACK   = 3,  /* Chunk data receive acknowledged */
  LAN_DEVS_INFO   = 4,  /* Transmit data about available devices */
  LAN_DEVS_NUM    = 5,  /* Transmit number of devices[] size */
  LAN_DEVS_EXS    = 6,  /* Packet with info about certain device */
  LAN_DEVS_ACK    = 7,  /* State of the device received */
  LAN_CMD_ACK     = 8,  /* Packet was received by PC */
  LAN_CMD_FIN     = 9,  /* Finish of the operation flag */
  LAN_SND_STAT    = 10, /* Send state to setup */
  LAN_REQ_STAT    = 11, /* Device request state */
  LAN_ANS_STAT    = 12, /* Device state answer */
  LAN_ERR_STAT    = 13, /* Error during change of the state */
  LAN_SETT_SET    = 14, /* Set settings value */
  LAN_SETT_GET    = 15, /* Get settings value */
  LAN_SETT_ACK    = 16, /* Settings were successfully changed */
  LAN_SETT_ERR    = 17, /* Error occurred during settings set */
} W5500_cmd_typedef;

typedef struct {
  W5500_cmd_typedef cmd_type;
  u32 pck_num;
  u32 dev_id;
  u32 data_sz;
  u8 data[4];
} w5500_pck;

typedef enum{
    ALGORITHM_OLD    =  0,
    ALGORITHM_NEW    =  1,
    ALGORITHM_FAST   =  2,
} Algorithm_sett;

typedef enum{
    POSITIVE_SIGN    =  0,
    NEGATIVE_SIGN    =  1,
} Sign_sett;

typedef enum{
    ALGORITHM_SET    =  0,  /* Choose phasemeter algorithm */
    SCALE_SET        =  1,  /* Set phasemeter scale        */
    SIGN_SET         =  2,  /* Set phasemeter sign + -     */
    ALGORITHM_GET    =  3,
    SCALE_GET        =  4,
    SIGN_GET         =  5,
} SETTINGS_Cmd;

typedef struct {
    uint8_t  sn;
    uint16_t len;
    uint16_t tx_wr;
    volatile uint8_t busy;
} w5500_dma_ctx_t;

void testLoop(void); //FIXME

void W5500_InitInterrupts(uint8_t s);
void W5500_init(void);            /* Initialization of W5500 module*/
W5500_RequestResult W5500_poll_IT(void);  /* Handle TCP server*/
void W5500_WaitForConnection(void);
void w5500_recv_pck(u16, SocketError*, i32*); /* Read available data from W5500 */

void w5500_endOfTransmission();

#endif /* INC_W5500_DRV_H_ */
