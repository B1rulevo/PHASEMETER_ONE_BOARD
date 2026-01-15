#ifndef INC_PHASEMETER_H_
#define INC_PHASEMETER_H_

#define ADC_CONVERTED_DATA_BUFFER_SIZE   ((uint32_t)  2)

typedef enum
{
  _4_2pi   = 0,
  _8_2pi   = 1,
  _16_2pi  = 2,
  _32_2pi  = 3,
  _64_2pi  = 4,
  _128_2pi = 5,
} ScaleValue;

void phasemeterStop(void);
void phasemeterLoopOld(void);
void phasemeterLoopNew(void);
void phasemeterLoopFast(void);

#endif /* INC_PHASEMETER_H_ */
