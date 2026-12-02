/*
 * ModbusRtu.h
 *
 *  Created on: Sep 17, 2026
 *      Author: 13197
 */

#ifndef INC_MODBUSRTU_H_
#define INC_MODBUSRTU_H_
#include "main.h"
#include <stdint.h>
#include<stdlib.h>
#include<stdio.h>
#include <stdbool.h>

#define SlaveID		1
#define BAUDRATE_1152  115200
#define BAUDRATE_96		9600

#define Holding_Reg		3
#define Write_singleReg		6

#define REG_Soil        0x01
#define REG_Temp        0x02
#define REG_Hum			0x03
#define REG_pumpCu      0x04
#define REG_pressure    0x05
#define REG_vibration   0x06
#define REG_flow        0x07
#define REG_rain        0x08
#define REG_status      0x09

#define START_ADDR		0x01
#define END_ADDR		0x11
#define MAX_READ_REGS   5

#define REG_WRITE_SLAVE_ID      0x0010
#define REG_WRITE_BAUDRATE      0x0011
#define REG_WRITE_PUMP_MAX_CURR 0x0012

#define BAUD_CODE_9600          0x2580
#define BAUD_CODE_19200         0x7800
#define BAUD_CODE_38400         0xF000
#define BAUD_CODE_57600         0x1680
#define BAUD_CODE_115200        0x4800


typedef struct
{
    uint16_t soil_moisture;		//ADDR	 	00 01	 00 02
    uint16_t temp;				//ADDR		00 03	 00 04
    uint16_t humidity;			//ADDR		00 05	 00 06
    uint16_t pump_current;		//ADDR		00 07	 00 08
    uint16_t pressure;			//ADDR		00 09	 00 0A
    uint16_t vibration;			//ADDR		00 0B	 00 0C
    uint16_t flow;				//ADDR		00 0D	 00 0E
    uint16_t rain_detect;		//ADDR 		00 0F	 00 11
    uint16_t status;			//ADDR
    uint16_t fault;

}sensor_shareData_t;


typedef struct
{
	uint32_t Baudrate;
	uint8_t SlaveId;
	uint8_t Pump_MaxCurrent;
	uint16_t soil_threshold;
}Device_sensor_Config_t;
typedef enum
{
	Illigal_slaveAddr = 0,
	Illigal_startAddr,
}mb_error_t;

void Modbus_Init();
void preTransmission();
void postTransmission();
void Send_Data( uint8_t *data,uint8_t size);
void Read();
HAL_StatusTypeDef write(uint8_t * Data,uint16_t Size);
void Sensor_data();
void update_data();
void requestFrame(uint8_t *reqbuff,uint8_t FunCode,uint16_t startAddr,uint8_t len);
void MbRead_HoldingRegister(uint16_t startAddress,uint8_t size);
void processReadHoldingRegisters();
void processWriteRegister();
void Response_frame(uint8_t funCode);
uint16_t CRC16 (const uint8_t *nData, uint8_t wLength);
uint16_t calculateCRC(uint8_t *buffer, uint8_t length);
bool checkCRC(uint8_t *buffer, uint8_t length);
void sendException(uint8_t slaveId, uint8_t funCode, uint8_t exceptionCode);

#endif /* INC_MODBUSRTU_H_ */
