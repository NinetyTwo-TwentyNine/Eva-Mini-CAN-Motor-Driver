#ifndef _PARAMS_MNGM_H
#define _PARAMS_MNGM_H

#include "main.h"


#define KILO_MILLI_TRANSLATION 1000
#define DECI_DECA_TRANSLATION 10
#define SECONDS_MINUTES_TRANSLATION 60

#define GRAMS_IN_KILOGRAM KILO_MILLI_TRANSLATION
#define DECIMETERS_IN_METER DECI_DECA_TRANSLATION
#define METERS_IN_KILOMETER KILO_MILLI_TRANSLATION
#define MILLIS_IN_SECOND KILO_MILLI_TRANSLATION
#define SECONDS_IN_MINUTE SECONDS_MINUTES_TRANSLATION
#define MINUTES_IN_HOUR SECONDS_MINUTES_TRANSLATION
#define SQUARE_METERS_IN_HECTARE 10000


// Flag and CRC positions (in half-words)
#define USER_DATA_SAVE_PAGE_ADDR 0x0800FC00
#define USER_DATA_SAVE_SIZE ((USER_PARAMS_COUNT + 1)*4)
#define USER_DATA_SAVE_INTERAVAL 300000 // 5 minutes

#define SAVE_POS_FLAG (USER_DATA_SAVE_SIZE/2 - 1)
#define SAVE_POS_CRC (USER_DATA_SAVE_SIZE/2 - 2)

#define SAVE_SLOTS_COUNT (1024/USER_DATA_SAVE_SIZE)

#define SAVE_FLAG_SLOT_EMPTY 0xFFFF
#define SAVE_FLAG_SLOT_VALID 0x0000

#define CRC_CALC_BGN 0xFFFF
#define CRC_CALC_XOR 0x1021


uint8_t setUserParameterInt(uint8_t pos, uint32_t parameter);
uint8_t setUserParameterFloat(uint8_t pos, float parameter);
uint32_t getUserParameterInt(uint8_t pos);
float getUserParameterFloat(uint8_t pos);
uint8_t checkIfSeederParamsAreSet(void);
uint8_t checkIfOtherParamsAreSet(void);


uint32_t getPow10(uint8_t pwr);
uint32_t calculateTimeMillis_fromArea(uint32_t seeder_speed_kmh, uint32_t seeder_width_m, uint8_t area_divider);
float calculateFanSpeed_fromSensorOutput(uint32_t pulses_per_turn_count, float sensor_frequency_hz);
float calculateSeederSpeed_fromSensorOutput(uint32_t wheel_diameter_dm, uint32_t pulses_per_wheel_count, float sensor_frequency_hz);
float calculateMotorSpeed_fromTime(uint32_t quota_kg_per_ha, uint8_t area_divider, uint32_t mass_per_turn_g, uint32_t time_total_millis);
float calculateMotorSpeed_fromSpeed(uint32_t quota_kg_per_ha, uint32_t seeder_width_m, uint32_t mass_per_turn_g, float seeder_speed_kmh);
float calculateQuota_fromSpeed(uint32_t seeder_width_m, float seeder_speed_kmh, uint32_t mass_per_turn_g, float motor_speed_turns_per_min);
float calculateAreaAddition_fromSpeed(float begin_speed_kmh, float end_speed_kmh, uint32_t time_millis, uint32_t seeder_width_m);

uint8_t performMotorSpeedCheck(float motor_speed);
float calculateMinSpeed_fromMotorSpeed(uint32_t quota_kg_per_ha, uint32_t seeder_width_m, uint32_t mass_per_turn_g);
float calculateMaxSpeed_fromMotorSpeed(uint32_t quota_kg_per_ha, uint32_t seeder_width_m, uint32_t mass_per_turn_g);

void save_user_params_batch(void);
void restore_user_params_batch(void);


extern uint8_t user_params_differentiate;
extern uint32_t user_params_array[];
extern uint64_t user_params_last_save_time;


#endif // _PARAMS_MNGM_H
