#include "bmp280.h"
#include "fsl_common.h"
#include "fsl_clock.h"
#include <stddef.h>
#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"


#define BMP280_REG_ID (0xD0U)
#define BMP280_CHIP_ID (0x58U)
#define BMP280_REG_STATUS (0xF3U)
#define BMP280_REG_CTRL_MEAS (0xF4U)
#define BMP280_REG_TEMP_MSB (0xFAU)
#define BMP280_REG_CALIB_T1 (0x88U)
/* osrs_t = x1, osrs_p = off, mode = forced (01). */
#define BMP280_CTRL_TEMP_FORCED (0x21U)
static uint16_t g_digT1;
static int16_t g_digT2;
static int16_t g_digT3;
static bool g_ready = false;
static status_t BMP280_ReadBytes(LPI2C_Type *base, uint8_t reg,
uint8_t *buffer, size_t length)
{
lpi2c_master_transfer_t transfer = {0};
if ((base == NULL) || (buffer == NULL) || (length == 0U))
{
return kStatus_InvalidArgument;
}
transfer.slaveAddress = BMP280_I2C_ADDRESS;
transfer.direction = kLPI2C_Read;
transfer.subaddress = reg;
transfer.subaddressSize = 1U;
transfer.data = buffer;
transfer.dataSize = length;
transfer.flags = kLPI2C_TransferDefaultFlag;
return LPI2C_MasterTransferBlocking(base, &transfer);
}
static status_t BMP280_WriteByte(LPI2C_Type *base, uint8_t reg, uint8_t value)
{
lpi2c_master_transfer_t transfer = {0};
if (base == NULL)
{
return kStatus_InvalidArgument;
}
transfer.slaveAddress = BMP280_I2C_ADDRESS;
transfer.direction = kLPI2C_Write;
transfer.subaddress = reg;
transfer.subaddressSize = 1U;
transfer.data = &value;
transfer.dataSize = 1U;
transfer.flags = kLPI2C_TransferDefaultFlag;
return LPI2C_MasterTransferBlocking(base, &transfer);
}
/* Conversion explicite du complement a deux, sans cast hors plage. */
static int16_t BMP280_DecodeS16(uint8_t lo, uint8_t hi)
{
uint16_t bits = (uint16_t)lo | ((uint16_t)hi << 8);
int32_t signedValue = (bits < 0x8000U) ? (int32_t)bits : ((int32_t)bits -
65536);
return (int16_t)signedValue;
}
status_t BMP280_Init(LPI2C_Type *base)
{
uint8_t chipId = 0U;
uint8_t calib[6] = {0};
status_t status;
g_ready = false;
status = BMP280_ReadBytes(base, BMP280_REG_ID, &chipId, 1U);
if (status != kStatus_Success) return status;
if (chipId != BMP280_CHIP_ID) return kStatus_Fail;
status = BMP280_ReadBytes(base, BMP280_REG_CALIB_T1, calib, sizeof(calib));
if (status != kStatus_Success) return status;
g_digT1 = (uint16_t)calib[0] | ((uint16_t)calib[1] << 8);
g_digT2 = BMP280_DecodeS16(calib[2], calib[3]);
g_digT3 = BMP280_DecodeS16(calib[4], calib[5]);
if ((g_digT1 == 0U) || (g_digT1 == 0xFFFFU)) return kStatus_Fail;
g_ready = true;
return kStatus_Success;
}
status_t BMP280_ReadTemperatureCentiC(LPI2C_Type *base,
int32_t *temperatureCentiC)
{
uint8_t raw[3] = {0};
uint8_t state = 0U;
uint32_t adcT;
int64_t x1, x2, tFine;
status_t status;
uint32_t tries;
if ((temperatureCentiC == NULL) || (!g_ready)) return
kStatus_InvalidArgument;
/* Une mesure unique; la pression est volontairement desactivee. */
status = BMP280_WriteByte(base, BMP280_REG_CTRL_MEAS,
BMP280_CTRL_TEMP_FORCED);
if (status != kStatus_Success) return status;
/* Delai conservateur et controle du bit measuring de 0xF3. */
//SDK_DelayAtLeastUs(10000U, CLOCK_GetCoreSysClkFreq());
vTaskDelay(pdMS_TO_TICKS(10U) + 1U);

for (tries = 0U; tries < 20U; ++tries)
{
status = BMP280_ReadBytes(base, BMP280_REG_STATUS, &state, 1U);
if (status != kStatus_Success) return status;
if ((state & 0x08U) == 0U) break;
//SDK_DelayAtLeastUs(1000U, CLOCK_GetCoreSysClkFreq());
vTaskDelay(1U);
}
if ((state & 0x08U) != 0U) return kStatus_Fail;
status = BMP280_ReadBytes(base, BMP280_REG_TEMP_MSB, raw, 3U);
if (status != kStatus_Success) return status;
adcT = ((uint32_t)raw[0] << 12) |
((uint32_t)raw[1] << 4) |
((uint32_t)raw[2] >> 4);
if (adcT == 0x80000U) return kStatus_Fail; /* valeur d'acquisition invalide
*/
/* Compensation de temperature de Bosch, intermediaires elargis a 64 bits. */
x1 = ((((int64_t)(adcT >> 3) - ((int64_t)g_digT1 << 1)) * g_digT2) >> 11);
x2 = ((((((int64_t)(adcT >> 4) - g_digT1) *
((int64_t)(adcT >> 4) - g_digT1)) >> 12) * g_digT3) >> 14);
tFine = x1 + x2;
*temperatureCentiC = (int32_t)((tFine * 5 + 128) >> 8);
return kStatus_Success;
}
