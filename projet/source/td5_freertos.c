#include <stdio.h>
#include "board.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "fsl_debug_console.h"
#include "fsl_gpio.h"
#include "fsl_port.h"

#include "FreeRTOS.h"
#include "task.h"
#include "xbee_uart.h"
#include "fsl_rtc.h"
#include "fsl_clock.h"
#include "fsl_lpi2c.h"
#include "fsl_common.h"
#include "bmp280.h"
#define MAX_CHAR 96  // dont ask why its in chap 12

/* 1 = carte émettrice ; 0 = carte réceptrice */
#define MODE_EMETTEUR 1
#define MESURE_PERIODE_MS  5000U
#define LED_PERIODE_MS 500U

#define RTC_INIT_YEAR    2026U
#define RTC_INIT_MONTH   1U
#define RTC_INIT_DAY     1U
#define RTC_INIT_HOUR    10U
#define RTC_INIT_MINUTE  30U
#define RTC_INIT_SECOND  0U


#define I2C_BASE LPI2C1
#define I2C_BAUD (100000U)


#define BMP180_ADDR (0x77U)
//#define BMP180_REG_CHIP_ID (0xD0U)




/*
* Une tâche FreeRTOS est une fonction qui reçoit un pointeur générique.
* Nous n'utilisons aucun paramètre dans ce TD, mais la signature doit
* respecter la forme attendue par FreeRTOS.
*/
static void Task_LED(void *pvParameters)
{	//uint8_t c = 0 ;
	CLOCK_EnableClock(kCLOCK_PortE);
	PORT_SetPinMux(BOARD_LED_RED_GPIO_PORT,
	BOARD_LED_RED_GPIO_PIN,
	kPORT_MuxAsGpio);
	LED_RED_INIT(LOGIC_LED_OFF);
	(void)pvParameters;
	for (;;)
	{

	/* Inverse l'état de la composante rouge de la LED RGB. */
	LED_RED_TOGGLE();
	/*
	* La tâche LED devient Blocked pendant environ 500 ms.
	* Une autre tâche peut alors utiliser le processeur.
	*/
	//c++;
	//PRINTF("%d\n",c);
	vTaskDelay(pdMS_TO_TICKS(LED_PERIODE_MS));
	}
}

static void Task_Mesure(void*pvParameters){

	/* TD2 : déclarer la variable/structure nécessaire pour recevoir l'heure. */

	rtc_datetime_t date = {0};   //why ?


	/* TD3 : déclarer la variable utilisée pour recevoir la température. */
	int32_t centiC; //temperature peut etre negative
	uint32_t magnitude;
	status_t status_temp ;

	/* Prévoir un espace pour construire le message à afficher/transmettre. */
	char message[MAX_CHAR];


	(void)pvParameters;


	while (1)
	{
	/* TD3/BMP280 : lancer la conversion forcee, attendre sa fin et lire la temperature
	compensee. */
	status_temp	= BMP280_ReadTemperatureCentiC(I2C_BASE, &centiC);

	if (status_temp == kStatus_Success){
	magnitude = (centiC < 0) ? -centiC : centiC;

	/* TD2 : lire l'heure courante dans la RTC. */
		RTC_GetDatetime(RTC, &date);
	/* TD2 + TD3 + chapitre 12 : construire le message HH:MM:SS + température avec un formatage
		borné et vérifier le résultat. */

		int n = snprintf (message, sizeof(message),
		"[%02u:%02u:%02u] Temperature : %s%d.%02d deg C\r\n",
		(unsigned int) date.hour,
		(unsigned int)date.minute,
		(unsigned int)date.second,
		(centiC < 0) ? "-" : "",
		(int)(magnitude / 100),
		(int)(magnitude % 100));



		//TODO :  add erreur si temperature perimee meme si message valide
		if ((n < 0) || ((size_t)n >= sizeof(message)))
		{
		/* Erreur de formatage ou message tronqué : ne pas transmettre comme si
		tout était valide. */

			PRINTF("format de message non valide\r\n");

		}

		/* TD1/TD2 : afficher le message sur la console OpenSDA. */
			else{

		PRINTF("%s",message);
		/* TD4 : transmettre exactement le même message au XBee. */
	#if MODE_EMETTEUR

//			PRINTF("Mode EMETTEUR.\r\n");
//
//				PRINTF("Appuyez sur une touche pour envoyer un message.\r\n");
//				GETCHAR();

				XBEE_UART_SendString(message);
				PRINTF("Message transmis au XBee .\r\n\r\n");

		#endif
	}

	}else
	{
	PRINTF("Erreur lecture BMP280, status=%d\r\n", (int)status_temp);
	}

	/* TD5 : attendre ~5 s en convertissant les millisecondes en ticks. */
	vTaskDelay(pdMS_TO_TICKS(MESURE_PERIODE_MS));
	//taskYIELD();
	}

}

static void InitI2C(void)
		{
		lpi2c_master_config_t masterConfig;
		uint32_t sourceClockHz;
		CLOCK_EnableClock(kCLOCK_PortC);
		PORT_SetPinMux(PORTC, 1U, kPORT_MuxAlt2); /* PTC1 -> SCL */
		PORT_SetPinMux(PORTC, 2U, kPORT_MuxAlt2); /* PTC2 -> SDA */
		/* Signature et choix horloge a confirmer avec SDK KL28 du laboratoire. */
		CLOCK_SetIpSrcDiv(kCLOCK_Lpi2c1, kCLOCK_IpSrcFircAsync, 0U, 0U);
		sourceClockHz = CLOCK_GetIpFreq(kCLOCK_Lpi2c1);
		LPI2C_MasterGetDefaultConfig(&masterConfig);
		masterConfig.baudRate_Hz = I2C_BAUD;
		LPI2C_MasterInit(I2C_BASE, &masterConfig, sourceClockHz);
		}

/*static status_t ReadChipId(uint8_t *chipId)
{
lpi2c_master_transfer_t transfer = {0};
transfer.slaveAddress = BMP180_ADDR;
transfer.direction = kLPI2C_Read;
transfer.subaddress = BMP180_REG_CHIP_ID;
transfer.subaddressSize = 1U;
transfer.data = chipId;
transfer.dataSize = 1U;
transfer.flags = kLPI2C_TransferDefaultFlag;
return LPI2C_MasterTransferBlocking(I2C_BASE, &transfer);
}
*/


//test xbee :

static void Task_TestXBee(void *pvParameters)
{
    (void)pvParameters;

    uint8_t caractere;

    PRINTF("Test XBee commence\r\n");

    vTaskDelay(pdMS_TO_TICKS(1100U));
    PRINTF("CHEESE\r\n");

    XBEE_UART_SendString("+++");
    PRINTF("cheese2\r\n");
    PRINTF("Commande envoyee\r\n");

    vTaskDelay(pdMS_TO_TICKS(1100U));

    PRINTF("Attente de la reponse XBee\r\n");

    for (int i = 0; i < 3; i++)
    {
        if (XBEE_UART_ReadByte(&caractere) == kStatus_Success)
        {
            PRINTF("%c", caractere);
        }
    }

    vTaskDelete(NULL);
}

int main(void)
{


/* Initialisation matérielle identique aux TD précédents. */
BOARD_InitPins();
BOARD_BootClockRUN();
BOARD_InitDebugConsole();

PRINTF("INF1633 - Station environnementale\r\n");
PRINTF("========================================\r\n");




/* TD2 : initialiser et régler la RTC. */

	rtc_config_t rtcConfig;
	status_t status_RTC;
	RTC_GetDefaultConfig(&rtcConfig);
	RTC_Init(RTC, &rtcConfig);
	RTC_SetClockSource(RTC);
	rtc_datetime_t date = {0};
	date.year   = RTC_INIT_YEAR;
	date.month  = RTC_INIT_MONTH;
	date.day    = RTC_INIT_DAY;
	date.hour   = RTC_INIT_HOUR;
	date.minute = RTC_INIT_MINUTE;
	date.second = RTC_INIT_SECOND;

	// 4. Chargement de la date/heure dans la RTC
		/* Le compteur doit être arrêté avant de modifier l'heure. */
		RTC_StopTimer(RTC);
		PRINTF("RTC initialisee............. OK\r\n");

		/*
		* Transfère la structure date vers le périphérique RTC.
		* La fonction retourne kStatus_Success si les valeurs sont
		* valides, sinon un état d'erreur.
		*/
		status_RTC = RTC_SetDatetime(RTC, &date);
		if (status_RTC != kStatus_Success)
		{
		PRINTF("Erreur : date ou heure invalide.\r\n");
		/* On arrête ici le programme pour rendre l'erreur visible. */
		while (1)
		{
		}
		}
		/* À partir d'ici, le périphérique commence à compter le temps. */
		RTC_StartTimer(RTC);



/* TD3 : initialiser I2C puis verifier l’ID 0x58 et les coefficients du BMP280. */

		status_t status_bmp;
		InitI2C();

		status_bmp = BMP280_Init(I2C_BASE);
		if (status_bmp != kStatus_Success)
		{
		PRINTF("Echec identification BMP280, statusbmp=%d\r\n", (int)status_bmp);
		PRINTF("Verifier 3.3V, GND, SDA, SCL, CSB, SDO et adresse.\r\n");
		while (1) {}
		}else{
		//PRINTF("BMP280 identifie (Chip ID 0x58).\r\n");
		PRINTF("BMP280 detecte.............. OK\r\n");
		}


/* TD4 : initialiser la liaison UART utilisée par le XBee. */
		status_t status_xbee = XBEE_UART_Init();
		if ( status_xbee != kStatus_Success)
		    {
		        PRINTF("ERREUR : LPUART XBee n'a pas pu etre initialise.\r\n");
		        while (1)
		        {
		        }
		    }else{
		PRINTF("UART2 / XBee local.......... OK\r\n");}
		//XBEE_UART_SendString("+++");

/* TD5 : créer Task_Mesure. Compléter tous les paramètres requis. */
		if (xTaskCreate(Task_Mesure,"Mesure",512U, NULL,1U,NULL) != pdPASS)
		{

			//are we gonna manipulate or suspend cette tache if so i might need to add a handle
		PRINTF("ERREUR : creation Task_Mesure\r\n");
		for (;;)
		{
		}
		}

//TODO : verifier prioriteee

///* TD5 : créer Task_LED. Compléter tous les paramètres requis. */
		if (xTaskCreate(Task_LED, "LED", 512U, NULL, 2U, NULL) != pdPASS)
		{
		    PRINTF("ERREUR : creation Task_LED\r\n");

		    for (;;)
		    {
		    }
		}


		//test

//		if (xTaskCreate(Task_TestXBee, "TestXBee", 512U, NULL, 1U, NULL) != pdPASS)
//		{
//		    PRINTF("ERREUR : creation Task_TestXBee\r\n");
//		    while (1) {}
//		}

/* TD5 : démarrer l'ordonnanceur. */
		PRINTF("Demarrage de l'ordonnanceur.\n\r\n");
		vTaskStartScheduler();


/* Cette partie ne devrait normalement pas être atteinte. */
while (1)
{
}

}


