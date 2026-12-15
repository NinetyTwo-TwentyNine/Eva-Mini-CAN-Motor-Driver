#include "frequency_calc_basic.h"

float sensor_frequency[SENSOR_COUNT_MAX] = {0};
uint64_t sensor_last_check_time[SENSOR_COUNT_MAX] = {0};

volatile uint32_t IC_Array32[IC_ARRAY32_SIZE][SENSOR_COUNT_MAX] = {{0}, {0}, {0}};
volatile uint8_t IC_Array8[IC_ARRAY8_SIZE][SENSOR_COUNT_MAX] = {{1}, {1}, {1}, {1}}; // Initialize the 'initial' pos (IC_ARRAY8_POS_CAPTURE_INITIAL) as true

	
uint32_t get_apb_timer_clock(TIM_TypeDef* sensor_timer)
{
	uint32_t ppre;
	if (sensor_timer == TIM1)
	{
		ppre = (RCC->CFGR & RCC_CFGR_PPRE2) >> RCC_CFGR_PPRE2_Pos;
	}
	else
	{
		ppre = (RCC->CFGR & RCC_CFGR_PPRE1) >> RCC_CFGR_PPRE1_Pos;
	}

  uint32_t hclk = SystemCoreClock;
	if (ppre < 4)
	{
		return hclk; // APB prescaler = 1
  }
  else
  {
		uint32_t div = 1 << (ppre - 3);  // maps 0b100=2, 0b101=4, etc.
		uint32_t pclk = hclk / div;

		// Timer clock doubles when APB prescaler > 1
		return pclk * 2;
  }
}

float calculate_frequency(uint8_t sensor_num)
{
	if (IC_Array32[IC_ARRAY32_POS_DIFF][sensor_num] == 0)
	{
		return 0;
	}
	
	float delta = IC_Array32[IC_ARRAY32_POS_DIFF][sensor_num];
	TIM_TypeDef* sensor_timer = sensor_address_timer[sensor_num]->timer;
	uint32_t clock_speed = get_apb_timer_clock(sensor_timer);
	uint32_t timer_clk_hz = clock_speed / (sensor_timer->PSC + 1);
	
	IC_Array8[IC_ARRAY8_POS_CAPTURE_COMPLETE][sensor_num] = 0;
	return (float)timer_clk_hz / delta;
}


void calculate_sensor_frequencies()
{
	for (uint8_t sensor_num = 0; sensor_num < SENSOR_COUNT_MAX; sensor_num++)
	{
		if (SENSADDR_MASK_TIMS & (1 << sensor_num))
		{
			if (IC_Array8[IC_ARRAY8_POS_CAPTURE_ERROR][sensor_num] == false && IC_Array8[IC_ARRAY8_POS_CAPTURE_COMPLETE][sensor_num] == true)
			{
				sensor_frequency[sensor_num] = calculate_frequency(sensor_num);
				sensor_last_check_time[sensor_num] = sys_timer;
			}
			else if (sys_timer - sensor_last_check_time[sensor_num] >= SENSOR_VALUE_LOST_TIME)
			{
				sensor_frequency[sensor_num] = 0;
			}
		}
	}
}

// Done in the input capture interrupts
void capture_value(TIM_TypeDef* timer, uint8_t channel)
{
	uint8_t sensor_num;
	for (uint8_t i = 0; i < SENSOR_COUNT_MAX; i++)
	{
		if (sensor_address_timer[i]->timer == timer && sensor_address_timer[i]->channel == channel)
		{
			sensor_num = i;
			break;
		}
		
		if (i == SENSOR_COUNT_MAX - 1)
		{
			return;
		}
	}
	
	if (IC_Array8[IC_ARRAY8_POS_CAPTURE_ERROR][sensor_num])
	{
		IC_Array8[IC_ARRAY8_POS_CAPTURE_ERROR][sensor_num] = 0;
		IC_Array8[IC_ARRAY8_POS_CAPTURE_COMPLETE][sensor_num] = 0;
		IC_Array8[IC_ARRAY8_POS_CAPTURE_INITIAL][sensor_num] = 1;
		IC_Array8[IC_ARRAY8_POS_OVERFLOW_COUNT][sensor_num] = 0;
	}
	
  uint32_t current_capture;
  switch(sensor_address_timer[sensor_num]->channel)
  {
    case 1: current_capture = LL_TIM_IC_GetCaptureCH1(sensor_address_timer[sensor_num]->timer); break;
    case 2: current_capture = LL_TIM_IC_GetCaptureCH2(sensor_address_timer[sensor_num]->timer); break;
    case 3: current_capture = LL_TIM_IC_GetCaptureCH3(sensor_address_timer[sensor_num]->timer); break;
    case 4: current_capture = LL_TIM_IC_GetCaptureCH4(sensor_address_timer[sensor_num]->timer); break;
		default: return;
  }
  IC_Array32[IC_ARRAY32_POS_VAL2][sensor_num] = current_capture;
  uint32_t last_capture = IC_Array32[IC_ARRAY32_POS_VAL1][sensor_num];

	if (IC_Array8[IC_ARRAY8_POS_OVERFLOW_COUNT][sensor_num] == 0 && last_capture > current_capture)
	{
		IC_Array8[IC_ARRAY8_POS_CAPTURE_ERROR][sensor_num] = 1;
	}
  if (!IC_Array8[IC_ARRAY8_POS_CAPTURE_INITIAL][sensor_num]) { 
    // Calculate difference, considering overflows
		uint32_t diff = (IC_Array8[IC_ARRAY8_POS_OVERFLOW_COUNT][sensor_num] * (sensor_address_timer[sensor_num]->timer->ARR + 1) + current_capture - last_capture);
    IC_Array32[IC_ARRAY32_POS_DIFF][sensor_num] = diff;
    
		if (diff == 0)
		{
			IC_Array8[IC_ARRAY8_POS_CAPTURE_ERROR][sensor_num] = 1;
		}
		IC_Array8[IC_ARRAY8_POS_CAPTURE_COMPLETE][sensor_num] = 1;
    IC_Array8[IC_ARRAY8_POS_OVERFLOW_COUNT][sensor_num] = 0; // reset overflow counter
  }
	IC_Array8[IC_ARRAY8_POS_CAPTURE_INITIAL][sensor_num] = 0;

  // Save current capture as last capture
  IC_Array32[IC_ARRAY32_POS_VAL1][sensor_num] = IC_Array32[IC_ARRAY32_POS_VAL2][sensor_num];
}

void update_overflow(TIM_TypeDef* timer)
{
	for (uint8_t i = 0; i < SENSOR_COUNT_MAX; i++)
	{
		if (sensor_address_timer[i]->timer == timer)
		{
			IC_Array8[IC_ARRAY8_POS_OVERFLOW_COUNT][i]++;
		}
	}
}
