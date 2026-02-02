#include "phasemeter.h"

#include "adc.h"
#include "dac.h"
#include "tim.h"

#include "stm32h7xx_it.h"

#include <stdint.h>
#include <string.h>

#define upperLimit  2700//2800
#define lowerLimit  1050//840//840
#define mediumVal   1875//1825

__attribute__((section(".dma_buffer")))
__attribute__((aligned(32)))
uint32_t adc_word = 0;

extern volatile uint8_t adc_fl;
extern volatile uint8_t trig_fl;
extern volatile uint8_t stair_fl;
extern volatile InterruptType int_fl;

ScaleValue phasemeterScale = _32_2pi;
int32_t phasemeterSign = 1;

const uint16_t twoPiVal[6] = {1024 - 1, 512 - 1, 256 - 1, 128 - 1, 64 - 1, 32 - 1};

static inline uint8_t getZone(uint16_t adc_val_1, uint16_t adc_val_2)
{
  if (adc_val_1 > adc_val_2) {
    if (adc_val_1 < lowerLimit)
      return 0;
    else
      return 1;
  }
  else {
    if (adc_val_2 > upperLimit)
      return 2;
    else
      return 3;
  }
}

static inline void waitTimer(void)
{
  while(!stair_fl) {
      __NOP();
  }
  stair_fl = 0;
}

static void drawStair(uint8_t scale)
{
  HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, (uint16_t)(0));
  HAL_TIM_Base_Start_IT(&htim4);
  waitTimer();
  HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, (uint16_t)(twoPiVal[scale]));
  waitTimer();
  HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, (uint16_t)(0));
  HAL_TIM_Base_Stop_IT(&htim4);
}

void phasemeterStop(void)
{
  /* Events after external interrupt */
  HAL_TIM_Base_Stop(&htim8);
  HAL_ADCEx_MultiModeStop_DMA(&hadc1);
  HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 0);
  __NOP();
}

void phasemeterLoopOld(void)
{
  ALIGN_32BYTES (uint16_t adc_val[ADC_CONVERTED_DATA_BUFFER_SIZE]);
  uint32_t Uout = 0;

  HAL_ADCEx_MultiModeStart_DMA(&hadc1, &adc_word, 1);
  HAL_TIM_Base_Start(&htim8);

                                     /* 2pi   pi/2  a   b   a/b = k, where k - k*pi*8 = 65536 for 4[2n]*/
//  const uint16_t Multiplier[6][4] = { {16384, 4096, 67, 29 },    /*  4[2pi]   */
//                                      {8192 , 2048, 67, 58 },    /*  8[2pi]   */
//                                      {4096 , 1024, 67, 116},    /*  16[2pi]  */
//                                      {2048 , 512 , 67, 232},    /*  32[2pi]  */
//                                      {1024 , 256 , 67, 464},    /*  64[2pi]  */
//                                      {512  , 128 , 67, 928} };  /*  128[2pi] */
 //66/29

  const uint16_t Multiplier[6][4] = {{16384, 4096, 512, 225},
                                     {8192 , 2048, 256, 225},
                                     {4096 , 1024, 128, 225},
                                     {2048 , 512 , 64,  225},
                                     {1024 , 256 , 32,  225},
                                     {512  , 128 , 16,  225}};
  int8_t zone = 0;

  ScaleValue Scale = phasemeterScale;

  int32_t __sign = phasemeterSign;
  int16_t fi_ref = 0, fi_curr = 0;
  int16_t buffer = 0;
  int8_t n;
  uint8_t channel = 0;

  zone = getZone(adc_val[0], adc_val[1]);

  if ((zone / 2) == 0)
    n = 1;
  else
    n = -1;

  channel = (zone % 2);

  fi_ref = (zone * Multiplier[Scale][1]) + n * (adc_val[channel] - mediumVal) * Multiplier[Scale][2] / Multiplier[Scale][3];

  while (!int_fl)
  {
    if (adc_fl) {

      SCB_InvalidateDCache_by_Addr(&adc_word, sizeof(adc_word));
      adc_val[0] = (uint16_t)(adc_word & 0xFFFF);
      adc_val[1] = (uint16_t)((adc_word >> 16) & 0xFFFF);

      /* определяем, находимся ли в рабочей зоне. если нет, то меняем ее */
      if (trig_fl) {
        drawStair(Scale);
        Uout = 4095;
        trig_fl = 0;

        zone = getZone(adc_val[0], adc_val[1]);

        if ((zone / 2) == 0)
          n = 1;
        else
          n = -1;
        channel = (zone % 2);

        fi_ref = (zone * Multiplier[Scale][1]) + n * (adc_val[channel] - mediumVal) * Multiplier[Scale][2] / Multiplier[Scale][3];
      }

      if (adc_val[channel] > upperLimit) {
        zone = zone + n;
        if (zone == 4) {
          zone = 0;
          fi_ref = fi_ref - Multiplier[Scale][0];
        }
        else if (zone == -1) {
          zone = 3;
          fi_ref = fi_ref + Multiplier[Scale][0];
        }
        if ((zone / 2) == 0)
          n = 1;
        else
          n = -1;
        channel = (zone % 2);
      }
      else if (adc_val[channel] < lowerLimit) {
        zone = zone - n;
        if (zone == 4) {
          zone = 0;
          fi_ref = fi_ref - Multiplier[Scale][0];
        }
        else if (zone == -1) {
          zone = 3;
          fi_ref = fi_ref + Multiplier[Scale][0];
        }
        if ((zone / 2) == 0)
          n = 1;
        else
          n = -1;
        channel = (zone % 2);
      }
      /* определяем, находимся ли в рабочей зоне. если нет, то меняем ее */

      fi_curr = (zone * Multiplier[Scale][1]) + n * (adc_val[channel] - mediumVal) * Multiplier[Scale][2] / Multiplier[Scale][3]; /* определяем текущий угол */

      if (__sign == 1) {
        buffer = Uout + (fi_curr - fi_ref); //phasemeterSign *

        if (Uout < 5000)
        {
          buffer = Uout + (fi_curr - fi_ref); //phasemeterSign *
          if (buffer > 0)
            Uout = buffer;
        }
        else
          Uout = Uout + (fi_curr - fi_ref); //phasemeterSign *
      }

      else {
        buffer = Uout - (fi_curr - fi_ref); //phasemeterSign *

        if (Uout < 5000)
        {
          buffer = Uout - (fi_curr - fi_ref); //phasemeterSign *
          if (buffer > 0)
            Uout = buffer;
        }
        else
          Uout = Uout - (fi_curr - fi_ref); //phasemeterSign *
      }


      fi_ref = fi_curr; /*  сохраняем значение на данном шаге */

      HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_L, (uint16_t)(Uout));
      adc_fl = 0;
    }
  }
  /* Events after external interrupt */
  HAL_TIM_Base_Stop(&htim8);
  HAL_ADCEx_MultiModeStop_DMA(&hadc1);
  HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 0);
  __NOP();
}

void phasemeterLoopNew(void)
{
  ALIGN_32BYTES (uint16_t adc_val[ADC_CONVERTED_DATA_BUFFER_SIZE]);
  uint32_t Uout = 0;

  HAL_ADCEx_MultiModeStart_DMA(&hadc1, &adc_word, 1);
  HAL_TIM_Base_Start(&htim8);

//                                    /* 2pi   pi/2  a   b   a/b = k, where k - k*pi*8 = 65536 for 4[2n]*/
//  const uint16_t Multiplier[6][4] = {{16384, 4096, 66, 29 },
//                                     {8192 , 2048, 67, 58 },
//                                     {4096 , 1024, 67, 116},
//                                     {2048 , 512 , 67, 232},
//                                     {1024 , 256 , 67, 464},
//                                     {512  , 128 , 67, 928}};

    /* 2pi   pi/2  a   b   a/b = k, where k - k*pi*8 = 65536 for 4[2n]*/ //FIXME
  const uint16_t Multiplier[6][4] = {{16384, 4096, 512, 225},
                                     {8192 , 2048, 256, 225},
                                     {4096 , 1024, 128, 225},
                                     {2048 , 512 , 64,  225},
                                     {1024 , 256 , 32,  225},
                                     {512  , 128 , 16,  225}};


  uint16_t buf_adc_val[ADC_CONVERTED_DATA_BUFFER_SIZE];
  buf_adc_val[0] = adc_val[0];
  buf_adc_val[1] = adc_val[1];

  int8_t zone = 0;

  int16_t d_fi;

  int16_t buffer = 0;
  int8_t n = phasemeterSign;
  int32_t __sign = phasemeterSign;
  uint8_t channel = 0;
  ScaleValue Scale = phasemeterScale;

  zone = getZone(adc_val[0], adc_val[1]);

  if ((zone / 2) == 0)
    n = 1;
  else
    n = -1;

  channel = (zone % 2);

  while (!int_fl)
  {
    if (adc_fl) {
      SCB_InvalidateDCache_by_Addr(&adc_word, sizeof(adc_word));
      adc_val[0] = (uint16_t)(adc_word & 0xFFFF);
      adc_val[1] = (uint16_t)((adc_word >> 16) & 0xFFFF);

      if (trig_fl) {
        drawStair(Scale);
        Uout = 4095;

        zone = getZone(adc_val[0], adc_val[1]);

        if ((zone / 2) == 0)
          n = 1;
        else
          n = -1;
        channel = (zone % 2);
        trig_fl = 0;
      }

      if (adc_val[channel] > upperLimit) {
        zone = zone + n;
        if (zone == 4) {
          zone = 0;
        }
        else if (zone == -1) {
          zone = 3;
        }
        if ((zone / 2) == 0)
          n = 1;
        else
          n = -1;
        channel = (zone % 2);
      }
      else if (adc_val[channel] < lowerLimit) {
        zone = zone - n;
        if (zone == 4) {
          zone = 0;
        }
        else if (zone == -1) {
          zone = 3;
        }
        if ((zone / 2) == 0)
          n = 1;
        else
          n = -1;
        channel = (zone % 2);
      }

      d_fi = (adc_val[channel] - buf_adc_val[channel]) * n * Multiplier[Scale][2] / Multiplier[Scale][3];

      /* Positive sign */
      if (__sign == 1) {//
        buffer = Uout + d_fi;

        if (Uout < 5000) {
          buffer = Uout + d_fi;
          if (buffer > 0)
            Uout = buffer;
        } else {
          Uout = Uout + d_fi;
        }
      }
      /* Negative sign */
      else {
        buffer = Uout - d_fi;
        if (Uout < 5000) {
          buffer = Uout - d_fi;
          if (buffer > 0)
            Uout = buffer;
        } else {
          Uout = Uout - d_fi;
        }
      }

//      DAC1->DHR12L1 = Uout & 0x0FFF;

      HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_L, (uint16_t)(Uout));

      buf_adc_val[0] = adc_val[0];
      buf_adc_val[1] = adc_val[1];

      adc_fl = 0;
    }
  }
  /* Events after external interrupt */
  HAL_TIM_Base_Stop(&htim8);
  HAL_ADCEx_MultiModeStop_DMA(&hadc1);
  HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_L, 0);
}

void phasemeterLoopFast(void)
{
  ALIGN_32BYTES (uint16_t adc_val[ADC_CONVERTED_DATA_BUFFER_SIZE]);
  uint32_t Uout = 0;

  HAL_ADCEx_MultiModeStart_DMA(&hadc1, &adc_word, 1);
  HAL_TIM_Base_Start(&htim8);

//                                     /* 2pi   pi/2  a   b   a/b = k, where k - k*pi*8 = 65536 for 4[2n]*/
//  const uint16_t Multiplier[6][4] = { {16384, 4096, 67, 29 },    /*  4[2pi]   */
//                                      {8192 , 2048, 67, 58 },    /*  8[2pi]   */
//                                      {4096 , 1024, 67, 116},    /*  16[2pi]  */
//                                      {2048 , 512 , 67, 232},    /*  32[2pi]  */
//                                      {1024 , 256 , 67, 464},    /*  64[2pi]  */
//                                      {512  , 128 , 67, 928} };  /*  128[2pi] */

  const uint16_t Multiplier[6][4] = {{16384, 4096, 512, 225},
                                     {8192 , 2048, 256, 225},
                                     {4096 , 1024, 128, 225},
                                     {2048 , 512 , 64,  225},
                                     {1024 , 256 , 32,  225},
                                     {512  , 128 , 16,  225}};
 //66/29
  int8_t zone = 0;

  ScaleValue Scale = phasemeterScale;

  int32_t __sign = phasemeterSign;
  int16_t fi_ref = 0, fi_curr = 0;
  int16_t buffer = 0;
  int8_t n;
  uint8_t channel = 0;

  int32_t k = (Multiplier[Scale][2] << 16) / Multiplier[Scale][3]; // FIXME

  zone = getZone(adc_val[0], adc_val[1]);

  if ((zone / 2) == 0)
    n = 1;
  else
    n = -1;

  channel = (zone % 2);

  fi_ref = (zone * Multiplier[Scale][1]) + n * (adc_val[channel] - mediumVal) * Multiplier[Scale][2] / Multiplier[Scale][3];

  while (!int_fl)
  {
    if (adc_fl) {

      SCB_InvalidateDCache_by_Addr(&adc_word, sizeof(adc_word));
      adc_val[0] = (uint16_t)(adc_word & 0xFFFF);
      adc_val[1] = (uint16_t)((adc_word >> 16) & 0xFFFF);

      /* определяем, находимся ли в рабочей зоне. если нет, то меняем ее */
      if (trig_fl) {
        drawStair(Scale);
        Uout = 4095;
        trig_fl = 0;

        zone = getZone(adc_val[0], adc_val[1]);

        n = (zone & 0x02) ? -1 : 1;
        channel = zone & 0x01;

        fi_ref = (zone * Multiplier[Scale][1]) + n * (adc_val[channel] - mediumVal) * Multiplier[Scale][2] / Multiplier[Scale][3];
      }

      if (adc_val[channel] > upperLimit) {
        zone = zone + n;
        if (zone == 4) {
          zone = 0;
          fi_ref = fi_ref - Multiplier[Scale][0];
        }
        else if (zone == -1) {
          zone = 3;
          fi_ref = fi_ref + Multiplier[Scale][0];
        }

        n = (zone & 0x02) ? -1 : 1;
        channel = zone & 0x01;

      }
      else if (adc_val[channel] < lowerLimit) {
        zone = zone - n;
        if (zone == 4) {
          zone = 0;
          fi_ref = fi_ref - Multiplier[Scale][0];
        }
        else if (zone == -1) {
          zone = 3;
          fi_ref = fi_ref + Multiplier[Scale][0];
        }

        n = (zone & 0x02) ? -1 : 1;
        channel = zone & 0x01;
      }
      /* определяем, находимся ли в рабочей зоне. если нет, то меняем ее */

//      fi_curr = (zone * Multiplier[Scale][1]) + n * (adc_val[channel] - mediumVal) * Multiplier[Scale][2] / Multiplier[Scale][3]; /* определяем текущий угол */


      fi_curr = zone * Multiplier[Scale][1]
              + ((n * (adc_val[channel] - mediumVal) * k) >> 16); //FIXME


      if (__sign == 1) {
        buffer = Uout + (fi_curr - fi_ref); //phasemeterSign *

        if (Uout < 5000)
        {
          buffer = Uout + (fi_curr - fi_ref); //phasemeterSign *
          if (buffer > 0)
            Uout = buffer;
        }
        else
          Uout = Uout + (fi_curr - fi_ref); //phasemeterSign *
      }

      else {
        buffer = Uout - (fi_curr - fi_ref); //phasemeterSign *

        if (Uout < 5000)
        {
          buffer = Uout - (fi_curr - fi_ref); //phasemeterSign *
          if (buffer > 0)
            Uout = buffer;
        }
        else
          Uout = Uout - (fi_curr - fi_ref); //phasemeterSign *
      }


      fi_ref = fi_curr; /*  сохраняем значение на данном шаге */

//      HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_L, (uint16_t)(Uout));
      DAC1->DHR12L1 = (uint16_t)(Uout);
//      DAC1->DHR12R1 = (uint32_t)(Uout & 0x0FFF);

      adc_fl = 0;
    }
  }
  /* Events after external interrupt */
  HAL_TIM_Base_Stop(&htim8);
  HAL_ADCEx_MultiModeStop_DMA(&hadc1);
  HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 0);
  __NOP();
}
