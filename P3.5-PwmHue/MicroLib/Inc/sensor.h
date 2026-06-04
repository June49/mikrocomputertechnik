#ifndef _SENSOR_H_
#define _SENSOR_H_
#define SENSOR_OK      1
#define SENSOR_ERROR   0
uint8_t AccelSensor_Init( void );
uint8_t AccelSensor_Read( int8_t *CWx, int8_t *CWy, int8_t *CWz );
uint8_t LightSensor_Init( void );
uint8_t LightSensor_Read( int16_t *Lux );
uint8_t TempHumSensor_Init( void );
uint8_t TempHumSensor_Read( int16_t *Temp, uint16_t *Hum );
#endif
