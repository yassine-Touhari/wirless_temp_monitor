#ifndef BMP280_H_
#define BMP280_H_
#include <stdint.h>
#include "fsl_lpi2c.h"
/* Modifier seulement après identification de l'adresse du module : 0x76 ou 0x77.
*/
#ifndef BMP280_I2C_ADDRESS
#define BMP280_I2C_ADDRESS (0x76U)
#endif
/* Identification et lecture des coefficients de compensation. */
status_t BMP280_Init(LPI2C_Type *base);
/* Conversion forcee, temperature compensee en centiemes de degre Celsius. */
status_t BMP280_ReadTemperatureCentiC(LPI2C_Type *base,
int32_t *temperatureCentiC);
#endif /* BMP280_H_ */
