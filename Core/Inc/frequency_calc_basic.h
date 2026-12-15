#ifndef _FCB_H
#define _FCB_H

typedef struct SensorAddress_Timer SENSADDR_TIM_TypeDef;
typedef struct SensorAddress_GPIO SENSADDR_GPIO_TypeDef;

#include "main.h"

#define IC_ARRAY32_SIZE 3
#define IC_ARRAY32_POS_VAL1 0
#define IC_ARRAY32_POS_VAL2 1
#define IC_ARRAY32_POS_DIFF 2

#define IC_ARRAY8_SIZE 4
#define IC_ARRAY8_POS_CAPTURE_INITIAL 0
#define IC_ARRAY8_POS_CAPTURE_COMPLETE 1
#define IC_ARRAY8_POS_CAPTURE_ERROR 2
#define IC_ARRAY8_POS_OVERFLOW_COUNT 3

struct SensorAddress_Timer
{
	TIM_TypeDef* timer;
	uint8_t channel;
};

struct SensorAddress_GPIO
{
  GPIO_TypeDef* port;
	uint32_t pin_mask;
};

void calculate_sensor_frequencies(void);

void capture_value(TIM_TypeDef* timer, uint8_t channel);
void update_overflow(TIM_TypeDef* timer);

extern uint64_t sensor_last_check_time[];
extern float sensor_frequency[];

#endif // _FCB_H
