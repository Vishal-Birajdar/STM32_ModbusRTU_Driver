/*
 * ModbusRtu.c
 *
 *  Created on: Sep 17, 2026
 *      Author: Vishal Birajdar
 */
#include "ModbusRtu.h"

UART_HandleTypeDef huart1;

uint8_t reqBuffer[10];
uint8_t Responsebuffer[24];
uint8_t error_code[8] = {0, 0, 0, 0, 0, 0, 0, 0};
uint8_t flag = 0;
uint8_t rxFlag = 0;
uint8_t rxLen = 0;
uint16_t holdingReg_data[20];

sensor_shareData_t Sensor_d;
Device_sensor_Config_t cfg = {
    .SlaveId = 1,
    .Baudrate = 115200,
    .Pump_MaxCurrent = 5,
    .soil_threshold = 5};
void Modbus_Init()
{
    // static void MX_USART1_UART_Init(void)

    /* USER CODE BEGIN USART1_Init 0 */

    /* USER CODE END USART1_Init 0 */

    /* USER CODE BEGIN USART1_Init 1 */

    /* USER CODE END USART1_Init 1 */
    huart1.Instance = USART1;
    huart1.Init.BaudRate = cfg.Baudrate;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart1) != HAL_OK)
    {
        Error_Handler();
    }
    /* USER CODE BEGIN USART1_Init 2 */

    /* USER CODE END USART1_Init 2 */
}
void preTransmission()
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET);
    HAL_Delay(1);
}
void postTransmission()
{
    HAL_Delay(1);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);
}
void Send_Data(uint8_t *data, uint8_t size)
{
    // HAL_StatusTypeDef st;
    // HAL_GPIO_WritePin(GPIOA,GPIO_PIN_8,GPIO_PIN_SET);
    if (HAL_UART_Transmit(&huart1, data, size, HAL_MAX_DELAY) != HAL_OK)
    {
        // HAL_GPIO_TogglePin(GPIOA,LD2_Pin);
        // HAL_Delay(100);
        flag = 1;
    }
    // HAL_GPIO_WritePin(GPIOA,GPIO_PIN_8,GPIO_PIN_RESET);
}
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance == USART1)
    {
        // Size = actual number of bytes received (can be less than buffer)
        // Process Size bytes from RxData
        rxFlag = 1;
        rxLen = Size;
        // Example: Echo back received data
        //  HAL_UART_Transmit(&huart2, RxData, Size, 10);

        // Re-enable for next reception
        HAL_UARTEx_ReceiveToIdle_IT(&huart1, reqBuffer, 10);
    }
}

void Read()
{
    HAL_UARTEx_ReceiveToIdle_IT(&huart1, reqBuffer, 10);
}

HAL_StatusTypeDef write(uint8_t *Data, uint16_t Size)
{
    HAL_StatusTypeDef uStatus;

    uStatus = HAL_UART_Transmit(&huart1, Data, Size, 200);
    if (uStatus != HAL_OK)
    {
        return uStatus;
    }
    return HAL_OK;
}
void Sensor_data()
{
    char buffer[150];
    uint8_t min = 1;
    uint8_t max = 50;
    // uint8_t rand_num = (rand()% (max-min + 1)) + min;
    // Sensor_data_t sData;
    Sensor_d.soil_moisture = 12; // rand()% (max-20 + 1) + 20;
    Sensor_d.temp = 28;          // rand()% (max-21 + 1) + 21;
    Sensor_d.humidity = 56;      // rand()% (85-50 + 1) + 50;
    Sensor_d.pump_current = 3;   // rand()% (8-min + 1) + min;
    Sensor_d.pressure = rand() % (5 - min + 1) + min;
    Sensor_d.vibration = rand() % (10 - min + 1) + min;
    Sensor_d.flow = rand() % (10 - min + 1) + min;
    Sensor_d.rain_detect = rand() % (30 - 20 + 1) + 20;
    Sensor_d.status = 1;
    Sensor_d.fault = 0x12;

    uint8_t len = snprintf(buffer, sizeof(buffer), // @suppress("Float formatting support")
                           "{\"soil_moisture\":%u,\"temperature\":%u,\"humidity\":%u,"
                           "\"pump_current\":%u,\"pressure\":%u,\"vibration\":%u,"
                           "\"flow\":%u, \"rain_detect\":%u,\"status\":%u,\"fault\":\"0x%02X\"}",
                           Sensor_d.soil_moisture, Sensor_d.temp, Sensor_d.humidity,
                           Sensor_d.pump_current, Sensor_d.pressure, Sensor_d.vibration,
                           Sensor_d.flow, Sensor_d.rain_detect, Sensor_d.status, Sensor_d.fault);
    // printf(" \nLength %d\n",reslen);
    HAL_Delay(10);

    // HAL_Delay(100);
}
void update_data()
{

    holdingReg_data[0] = Sensor_d.soil_moisture;
    holdingReg_data[1] = Sensor_d.temp;
    holdingReg_data[2] = Sensor_d.humidity;
    holdingReg_data[3] = Sensor_d.pump_current;
    holdingReg_data[4] = Sensor_d.pressure;
    holdingReg_data[5] = Sensor_d.vibration;
    holdingReg_data[6] = Sensor_d.flow;
    holdingReg_data[7] = Sensor_d.rain_detect;
    holdingReg_data[8] = Sensor_d.status;
}
// for master request for reading slave data
void requestFrame(uint8_t *reqbuff, uint8_t FunCode, uint16_t startAddr, uint8_t len)
{
    reqbuff[0] = cfg.SlaveId;
    reqbuff[1] = FunCode;
    reqbuff[2] = len;
    reqbuff[3] = (startAddr << 8) & 0xff;
    reqbuff[4] = (startAddr & 0xff);
    uint16_t crc = CRC16(reqBuffer, 6);
    reqbuff[5] = (crc << 8) & 0xff;
    reqbuff[6] = (crc & 0xff);
    // reqBuffer[7] = SlaveID;
    preTransmission();
    write(reqBuffer, sizeof(reqbuff));
    postTransmission();
}
// for working as master
void MbRead_HoldingRegister(uint16_t startAddress, uint8_t size)
{
    requestFrame(reqBuffer, Holding_Reg, startAddress, size);
}
// for working as slave
void processReadHoldingRegisters()
{
    uint8_t receivedSlaveId = reqBuffer[0];
    uint16_t startAddress = (reqBuffer[2] << 8) | reqBuffer[3];
    uint16_t registercnt = (reqBuffer[4] << 8) | reqBuffer[5];

    // uint16_t offset = startAddress + registercnt;
    if (receivedSlaveId != cfg.SlaveId)
    {
    	sendException(cfg.SlaveId, Holding_Reg, 0x01);
        return;
    }

    // 2. Validate Register Count (Quantity)
    if (registercnt == 0 || registercnt > MAX_READ_REGS)
    {
        sendException(cfg.SlaveId, Holding_Reg, 0x03); // 0x03 = Illegal Data Value
        return;
    }

    // 3. Validate Address Range (Start and End boundary)
    if (startAddress < START_ADDR ||
        (startAddress + registercnt - 1) > END_ADDR)
    {
        sendException(cfg.SlaveId, Holding_Reg, 0x02); // 0x02 = Illegal Data Address
        return;
    }
    if(!checkCRC(reqBuffer, 6))
    {
    	sendException(cfg.SlaveId, Holding_Reg, 0x04);
    	return;
    }
    if(rxLen > 8)
    {
		sendException(cfg.SlaveId, Holding_Reg, 0x04);
		return;
    }
    Responsebuffer[0] = cfg.SlaveId;
    Responsebuffer[1] = Holding_Reg;
    Responsebuffer[2] = registercnt * 2;

    uint16_t txIdx = 3;

    // Fill 16-bit register data (Big-Endian: High byte first)
    for (uint16_t i = 0; i < registercnt; i++)
    {
        uint16_t regIndex = (startAddress + i) - START_ADDR;
        uint16_t regValue = holdingReg_data[regIndex];

        Responsebuffer[txIdx++] = (regValue >> 8) & 0xFF; // High Byte
        Responsebuffer[txIdx++] = regValue & 0xFF;        // Low Byte
    }

    // Calculate CRC over [SlaveID + FC + ByteCount + Data]
   // uint16_t crc = CRC16(Responsebuffer, txIdx);
    uint16_t crc = calculateCRC(Responsebuffer, txIdx);
    Responsebuffer[txIdx++] = crc & 0xFF;        // CRC Low
    Responsebuffer[txIdx++] = (crc >> 8) & 0xFF; // CRC High

    preTransmission();
    write(Responsebuffer, txIdx); // Send actual response size
    postTransmission();
}
void processWriteRegister()
{
    /*
     * 00 10 changing a slave Id
     * 00 11 changing a baud rate of device
     * 00 12 changing a pump maximum current threshold
     */

    uint8_t receivedSlaveId = reqBuffer[0];
    uint8_t functionCode = reqBuffer[1];
    uint16_t regAddress = (reqBuffer[2] << 8) | reqBuffer[3];
    uint16_t regValue = (reqBuffer[4] << 8) | reqBuffer[5];

    // 1. Verify Slave ID (Ignore silently if not for this device)
    if (receivedSlaveId != cfg.SlaveId && receivedSlaveId != 0x00)
    {
        return;
    }

    // 2. Verify Function Code (0x06 = Write Single Register)
    if (functionCode != 0x06)
    {
        sendException(cfg.SlaveId, functionCode, 0x01); // 0x01 = Illegal Function
        return;
    }

    uint8_t baudRateChanged = 0;
    uint32_t newBaudRate = cfg.Baudrate;

    // 3. Process Target Registers
    switch (regAddress)
    {
    case REG_WRITE_SLAVE_ID:
        // Valid Modbus RTU slave addresses are 1 to 247
        if (regValue >= 1 && regValue <= 247)
        {
            cfg.SlaveId = (uint8_t)regValue;
        }
        else
        {
            sendException(cfg.SlaveId, functionCode, 0x03); // 0x03 = Illegal Data Value
            return;
        }
        break;

    case REG_WRITE_BAUDRATE:
        switch (regValue)
        {
        case BAUD_CODE_9600: // regValue 0x2580
            newBaudRate = 9600;
            baudRateChanged = 1;
            break;
        case BAUD_CODE_19200: // regValue 0x7800
            newBaudRate = 19200;
            baudRateChanged = 1;
            break;
        case BAUD_CODE_38400: // regValue 0xF000
            newBaudRate = 38400;
            baudRateChanged = 1;
            break;
        case BAUD_CODE_57600: // regValue 0x1680
            newBaudRate = 57600;
            baudRateChanged = 1;
            break;
        case BAUD_CODE_115200: // regValue 0x4800
            newBaudRate = 115200;
            baudRateChanged = 1;
            break;
        default:
            sendException(cfg.SlaveId, functionCode, 0x03); // Invalid Baud code
            return;
        }
        break;

    case REG_WRITE_PUMP_MAX_CURR:
        // Full 16-bit value used safely
        cfg.Pump_MaxCurrent = regValue;
        break;

    default:
        sendException(cfg.SlaveId, functionCode, 0x02); // 0x02 = Illegal Data Address
        return;
    }

    preTransmission();
    write(reqBuffer, 8); // Echo the received request back to Master
    postTransmission();

    if (baudRateChanged)
    {
        cfg.Baudrate = newBaudRate;
        HAL_UART_DeInit(&huart1);
        // HAL_Delay(1);
        // Reinit_UART(cfg.Baudrate); // Reconfigure your STM32 UART peripheral
        Modbus_Init();
    }
}
void Response_frame(uint8_t funCode)
{
    if (rxFlag == 1)
    {
        // HAL_GPIO_WritePin(GPIOA,LD2_Pin,SET);SlaveID
        rxFlag = 0;
        if (reqBuffer[0] == cfg.SlaveId)
        {
            if (reqBuffer[1] == Holding_Reg)
            {
                processReadHoldingRegisters();
            }
            else if (reqBuffer[1] == 0x06)
            {
                processWriteRegister();
            }
            else
            {
            	sendException(cfg.SlaveId, reqBuffer[1], 0x01);
            }
        }
    }
}
void sendException(uint8_t slaveId, uint8_t funCode, uint8_t exceptionCode)
{
    Responsebuffer[0] = slaveId;
    Responsebuffer[1] = funCode | 0x80; // MSB set indicates error (e.g. 0x83)
    Responsebuffer[2] = exceptionCode;  // 0x02 = Illegal Address, 0x03 = Illegal Value

    uint16_t crc = CRC16(Responsebuffer, 3);
    Responsebuffer[3] = crc & 0xFF;        // CRC Low
    Responsebuffer[4] = (crc >> 8) & 0xFF; // CRC High

    preTransmission();
    write(Responsebuffer, 5); // Send exactly 5 bytes
    postTransmission();
}

uint16_t CRC16(const uint8_t *nData, uint8_t wLength)
{
    static const uint16_t wCRCTable[] = {
        0X0000, 0XC0C1, 0XC181, 0X0140, 0XC301, 0X03C0, 0X0280, 0XC241,
        0XC601, 0X06C0, 0X0780, 0XC741, 0X0500, 0XC5C1, 0XC481, 0X0440,
        0XCC01, 0X0CC0, 0X0D80, 0XCD41, 0X0F00, 0XCFC1, 0XCE81, 0X0E40,
        0X0A00, 0XCAC1, 0XCB81, 0X0B40, 0XC901, 0X09C0, 0X0880, 0XC841,
        0XD801, 0X18C0, 0X1980, 0XD941, 0X1B00, 0XDBC1, 0XDA81, 0X1A40,
        0X1E00, 0XDEC1, 0XDF81, 0X1F40, 0XDD01, 0X1DC0, 0X1C80, 0XDC41,
        0X1400, 0XD4C1, 0XD581, 0X1540, 0XD701, 0X17C0, 0X1680, 0XD641,
        0XD201, 0X12C0, 0X1380, 0XD341, 0X1100, 0XD1C1, 0XD081, 0X1040,
        0XF001, 0X30C0, 0X3180, 0XF141, 0X3300, 0XF3C1, 0XF281, 0X3240,
        0X3600, 0XF6C1, 0XF781, 0X3740, 0XF501, 0X35C0, 0X3480, 0XF441,
        0X3C00, 0XFCC1, 0XFD81, 0X3D40, 0XFF01, 0X3FC0, 0X3E80, 0XFE41,
        0XFA01, 0X3AC0, 0X3B80, 0XFB41, 0X3900, 0XF9C1, 0XF881, 0X3840,
        0X2800, 0XE8C1, 0XE981, 0X2940, 0XEB01, 0X2BC0, 0X2A80, 0XEA41,
        0XEE01, 0X2EC0, 0X2F80, 0XEF41, 0X2D00, 0XEDC1, 0XEC81, 0X2C40,
        0XE401, 0X24C0, 0X2580, 0XE541, 0X2700, 0XE7C1, 0XE681, 0X2640,
        0X2200, 0XE2C1, 0XE381, 0X2340, 0XE101, 0X21C0, 0X2080, 0XE041,
        0XA001, 0X60C0, 0X6180, 0XA141, 0X6300, 0XA3C1, 0XA281, 0X6240,
        0X6600, 0XA6C1, 0XA781, 0X6740, 0XA501, 0X65C0, 0X6480, 0XA441,
        0X6C00, 0XACC1, 0XAD81, 0X6D40, 0XAF01, 0X6FC0, 0X6E80, 0XAE41,
        0XAA01, 0X6AC0, 0X6B80, 0XAB41, 0X6900, 0XA9C1, 0XA881, 0X6840,
        0X7800, 0XB8C1, 0XB981, 0X7940, 0XBB01, 0X7BC0, 0X7A80, 0XBA41,
        0XBE01, 0X7EC0, 0X7F80, 0XBF41, 0X7D00, 0XBDC1, 0XBC81, 0X7C40,
        0XB401, 0X74C0, 0X7580, 0XB541, 0X7700, 0XB7C1, 0XB681, 0X7640,
        0X7200, 0XB2C1, 0XB381, 0X7340, 0XB101, 0X71C0, 0X7080, 0XB041,
        0X5000, 0X90C1, 0X9181, 0X5140, 0X9301, 0X53C0, 0X5280, 0X9241,
        0X9601, 0X56C0, 0X5780, 0X9741, 0X5500, 0X95C1, 0X9481, 0X5440,
        0X9C01, 0X5CC0, 0X5D80, 0X9D41, 0X5F00, 0X9FC1, 0X9E81, 0X5E40,
        0X5A00, 0X9AC1, 0X9B81, 0X5B40, 0X9901, 0X59C0, 0X5880, 0X9841,
        0X8801, 0X48C0, 0X4980, 0X8941, 0X4B00, 0X8BC1, 0X8A81, 0X4A40,
        0X4E00, 0X8EC1, 0X8F81, 0X4F40, 0X8D01, 0X4DC0, 0X4C80, 0X8C41,
        0X4400, 0X84C1, 0X8581, 0X4540, 0X8701, 0X47C0, 0X4680, 0X8641,
        0X8201, 0X42C0, 0X4380, 0X8341, 0X4100, 0X81C1, 0X8081, 0X4040};

    uint8_t nTemp;
    uint16_t wCRCWord = 0xFFFF;

    while (wLength--)
    {
        nTemp = *nData++ ^ wCRCWord;
        wCRCWord >>= 8;
        wCRCWord ^= wCRCTable[nTemp];
    }
    return wCRCWord;
} // End: CRC16
uint16_t calculateCRC(uint8_t *buffer, uint8_t length)
{
  uint16_t crc = 0xFFFF;
  for (uint8_t pos = 0; pos < length; pos++)
  {
    crc ^= (uint16_t)buffer[pos];
    for (uint8_t i = 8; i != 0; i--)
    {
      if ((crc & 0x0001) != 0)
      {
        crc >>= 1;
        crc ^= 0xA001;
      }
      else
      {
        crc >>= 1;
      }
    }
  }
  return crc;
}

bool checkCRC(uint8_t *buffer, uint8_t length)
{
  uint16_t receivedCRC = (buffer[length + 1] << 8) | buffer[length];
  uint16_t calculatedCRC = calculateCRC(buffer, length);
  return (receivedCRC == calculatedCRC);
}

