/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include "lcd.h"
#include <string.h>
#include <math.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
 I2C_HandleTypeDef hi2c1;

RTC_HandleTypeDef hrtc;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

osThreadId Task_1Handle;
osThreadId Task_2Handle;
osThreadId Task_3Handle;
osThreadId Task_4Handle;
osSemaphoreId input_semaphoreHandle;
osSemaphoreId gps_semaphoreHandle;
osSemaphoreId gsm_semaphoreHandle;
osSemaphoreId number_semaphoreHandle;
/* USER CODE BEGIN PV */
uint8_t Time_Date[8];
uint8_t Mem_Write_data[8]={0x00,0x56,0x10,0x06,0x30,0x11,0x23};
 char raw_data[1024];
 char gprmc_buffer[128];
int temp,number=2,Temp,hum=75;
unsigned char Fetch[50];
uint8_t Tx_Buff[8];
uint8_t raw_data_index = 0;
uint8_t gprmc_index = 0;
char I2c_Number_Buf[10],Rx_Buff[100];;
char Temp_Value[2],value[7];
unsigned char str1[50];
char str[50];
long double lon,lat,ti;
double longitude;
double latitude;
double altitude;
double lat_hemisphere;
double lon_hemisphere;
char time[10]; // for HH:MM:SS format
char link[100];
int arr[6];
char rtc[7];
int GPS_Data_flag=0;
int GPS_Data_Ready=0;
int ent,up;
char monumber[10]="9985798499";		//Default mobile number
char sms[30],num[16];
int task1_flag=1,task2_flag,task3_flag,task4_flag;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_RTC_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
void Producer_Task(void const * argument);
void Consumer_Task(void const * argument);
void GSM_Task(void const * argument);
void Configuration_mode(void const * argument);

/* USER CODE BEGIN PFP */
int response(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
long double extract(double input)     //problem
{
	int a,b,c;
	int degrees = (int)input;
	a=degrees/100;
//	printf("Degrees : %d\n", a);
	b=degrees%100;
//	printf("Degrees: %d\n", b);
	float remaining = input - degrees;
	c=remaining*100;
//	printf("seconds: %d\n", c);
	long double res=a+b/60.0+c/3600.0;
	return res;
}

void parseGPRMC(char *gprmc_sentence, char *time_utc, double *latitude, double *longitude)   //working fine
	{
    char *token = strtok(gprmc_sentence, ",");
    int i = 0;

		while (token != NULL)
		{
			switch (i) {
				case 1:
					strcpy(time_utc, token);
					break;
				case 3:
					*latitude = atof(token);
					break;
				case 5:
					*longitude = atof(token);
					break;
			}

			token = strtok(NULL, ",");
			i++;
		}
	}



void addTime(int arr[])
{
    // Extract hours, minutes, and seconds from the input array
    int hours = arr[0] * 10 + arr[1];
    int minutes = arr[2] * 10 + arr[3];
    int seconds = arr[4] * 10 + arr[5];

    // Add 5 hours and 30 minutes
    hours += 5;
    minutes += 30;

    // Adjust hours and minutes if necessary
    if (minutes >= 60)
    {
        hours += minutes / 60;
        minutes %= 60;
    }
    if (hours >= 24)
    {
        hours %= 24;
    }

    // Update the input array with the new time
    arr[0] = hours / 10;
    arr[1] = hours % 10;
    arr[2] = minutes / 10;
    arr[3] = minutes % 10;
    arr[4] = seconds / 10;
    arr[5] = seconds % 10;
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_RTC_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  RM_LCD_Init();
    RM_LCD_Goto(5,1);
       RM_LCD_PutStr("V1.0");
    	 const char message[] = "SMART TRACKING SYSTEM                ";
    for (int i = 0; message[i] != '\0'; i++)
    	{
    		RM_LCD_Goto(0,0);
    		if(message[i]=='M' && message[i+1]==' ')
    			break;
    		sprintf(str, "%s",&message[i]);
    			RM_LCD_PutStr(str);
    			HAL_Delay(200);
    }
      RM_LCD_Clear();
      HAL_Delay(500);
   memset(raw_data,'\0',1024);
  /* USER CODE END 2 */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* Create the semaphores(s) */
  /* definition and creation of input_semaphore */
  osSemaphoreDef(input_semaphore);
  input_semaphoreHandle = osSemaphoreCreate(osSemaphore(input_semaphore), 1);

  /* definition and creation of gps_semaphore */
  osSemaphoreDef(gps_semaphore);
  gps_semaphoreHandle = osSemaphoreCreate(osSemaphore(gps_semaphore), 1);

  /* definition and creation of gsm_semaphore */
  osSemaphoreDef(gsm_semaphore);
  gsm_semaphoreHandle = osSemaphoreCreate(osSemaphore(gsm_semaphore), 1);

  /* definition and creation of number_semaphore */
  osSemaphoreDef(number_semaphore);
  number_semaphoreHandle = osSemaphoreCreate(osSemaphore(number_semaphore), 1);

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* definition and creation of Task_1 */
  osThreadDef(Task_1, Producer_Task, osPriorityNormal, 0, 128);
  Task_1Handle = osThreadCreate(osThread(Task_1), NULL);

  /* definition and creation of Task_2 */
  osThreadDef(Task_2, Consumer_Task, osPriorityIdle, 0, 128);
  Task_2Handle = osThreadCreate(osThread(Task_2), NULL);

  /* definition and creation of Task_3 */
  osThreadDef(Task_3, GSM_Task, osPriorityIdle, 0, 128);
  Task_3Handle = osThreadCreate(osThread(Task_3), NULL);

  /* definition and creation of Task_4 */
  osThreadDef(Task_4, Configuration_mode, osPriorityIdle, 0, 128);
  Task_4Handle = osThreadCreate(osThread(Task_4), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */
  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_LSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 84;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief RTC Initialization Function
  * @param None
  * @retval None
  */
static void MX_RTC_Init(void)
{

  /* USER CODE BEGIN RTC_Init 0 */

  /* USER CODE END RTC_Init 0 */

  /* USER CODE BEGIN RTC_Init 1 */

  /* USER CODE END RTC_Init 1 */

  /** Initialize RTC Only
  */
  hrtc.Instance = RTC;
  hrtc.Init.HourFormat = RTC_HOURFORMAT_24;
  hrtc.Init.AsynchPrediv = 127;
  hrtc.Init.SynchPrediv = 255;
  hrtc.Init.OutPut = RTC_OUTPUT_DISABLE;
  hrtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
  hrtc.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;
  if (HAL_RTC_Init(&hrtc) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN RTC_Init 2 */

  /* USER CODE END RTC_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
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

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 9600;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LCD_D4_Pin|LCD_D5_Pin|LCD_D6_Pin|GPIO_PIN_12
                          |RED_LED_Pin|GREEN_LED_Pin|LCD_D7_Pin|LCD_RS_Pin
                          |LCD_RW_Pin|LCD_EN_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : LCD_D4_Pin LCD_D5_Pin LCD_D6_Pin RED_LED_Pin
                           GREEN_LED_Pin LCD_D7_Pin LCD_RS_Pin LCD_RW_Pin
                           LCD_EN_Pin */
  GPIO_InitStruct.Pin = LCD_D4_Pin|LCD_D5_Pin|LCD_D6_Pin|RED_LED_Pin
                          |GREEN_LED_Pin|LCD_D7_Pin|LCD_RS_Pin|LCD_RW_Pin
                          |LCD_EN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PB12 */
  GPIO_InitStruct.Pin = GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : UP_SW_Pin DW_SW_Pin ENT_SW_Pin */
  GPIO_InitStruct.Pin = UP_SW_Pin|DW_SW_Pin|ENT_SW_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/* USER CODE BEGIN Header_Producer_Task */
/**
  * @brief  Function implementing the Task_1 thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_Producer_Task */
void Producer_Task(void const * argument)
{
  /* USER CODE BEGIN 5 */
  /* Infinite loop */
  for(;;)
  {
	  RM_LCD_Clear();
	 	          RM_LCD_Goto(0,0);
	 		      RM_LCD_PutStr("SW_ENT->For GPS ");
	 		      RM_LCD_Goto(0,1);
	 		      RM_LCD_PutStr("SW_UP->Chng M.No");
	 		   ent=HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_10);
	 		    // osDelay(500);
	 		     up=HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_8);
	 		  // osDelay(500);
	 		      if(ent == 0)
	 		      {
	 		      task2_flag=1;
	 		    	osSemaphoreRelease(gps_semaphoreHandle);
	 		    	 HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_13);
	 		    	//ent=1;
	 		      }
	 		      if(up == 0)
	 		      {
	 		    	 task4_flag=1;
	 		       //	 osSemaphoreRelease(number_semaphoreHandle);
	 		        HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_14);
	 		       	//up=1;
	 		      }
    osDelay(6000);
  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_Consumer_Task */
/**
* @brief Function implementing the Task_2 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Consumer_Task */
void Consumer_Task(void const * argument)
{
  /* USER CODE BEGIN Consumer_Task */
  /* Infinite loop */
  for(;;)
  {
		osSemaphoreWait(gps_semaphoreHandle, osWaitForever);
	 if(task2_flag)	  {
		    task2_flag=0;
	            RM_LCD_Clear();
	  	        RM_LCD_PutStr("Getting GPS DATA");
	  	        HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_13);
	  	        memset(raw_data,'\0',1024);
	  	      	HAL_UART_Receive(&huart1,(uint8_t*)raw_data,1024,500);
	           	HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_13);
	          	RM_LCD_Clear();
	  	        RM_LCD_PutStr("GOT GPS DATA");
	  	      	while (raw_data[raw_data_index] != '\0')
	  	      	{
	  	      	 	 if (strncmp(raw_data + raw_data_index, "$GPRMC", 6) == 0)
	  	      	  	{
	  	      	  	      strncpy(gprmc_buffer, raw_data + raw_data_index, strlen(raw_data) - raw_data_index);
	  	      	  	      gprmc_index = strlen(raw_data) - raw_data_index;
	  	      	  	      raw_data_index += gprmc_index;
	  	      	  	      break;
	  	      	    }

	  	      	  	    raw_data_index++;
	  	      	 }
	  	      	 gprmc_buffer[gprmc_index] = '\0';
//						 RM_LCD_Clear();
//  	        RM_LCD_PutStr("passing data to gsm");
	  	      	//if (strlen(gprmc_buffer) > 0)
	  	     //  {
	  	      	  	RM_LCD_Clear();
	  	      	   	RM_LCD_PutStr("DATA extracting");
	  	      	    parseGPRMC(gprmc_buffer, time, &latitude, &longitude);
	  	      	  	lat=extract(latitude);
	  	      	  	lon=extract(longitude);
	  	      	/*  	for (int i = 0; i < 6; ++i)
	  	      	  	{
	  	      	  	     arr[i] = time[i] - '0';
	  	      	  	}
	  	      	  	addTime(arr);
   	  			      for (int i = 0,j=0; i < 6; ++i,j++)
	  	      	    {
	  	      	  		rtc[j] = arr[i] + '0';
	  	      	  		if(i==2 || i==4)
	  	      	  		{
	  	      	  		   		rtc[j]=':';
	  	      	  		   		j++;
	  	      	  		   		rtc[j] = arr[i] + '0';
	  	      	  		}
	  	      	  	 }*/
   	  			      // RM_LCD_Clear();
	  	      	  //	 RM_LCD_PutStr(rtc);
	  	      	  	 memset(link,0,1024);
	      	  		   sprintf(link,"https://www.google.com/maps/@%.7Lf,%.7Lf,15z?entry=ttu",lat,lon);
	  	      	  	 //osDelay(100);
	  	      	  	// memset(raw_data,0,1024);
		  	      	  	RM_LCD_Clear();
		  	       task3_flag=1;
		  	      	  	RM_LCD_PutStr("Link Generated");

	  	      //	 }
	  	      	  //  osSemaphoreRelease(gsm_semaphoreHandle);
	  	      	  	}
    osDelay(1200);
  }
  /* USER CODE END Consumer_Task */
}

/* USER CODE BEGIN Header_GSM_Task */
/**
* @brief Function implementing the Task_3 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_GSM_Task */
void GSM_Task(void const * argument)
{
  /* USER CODE BEGIN GSM_Task */
  /* Infinite loop */
  for(;;)
  {
	/*osSemaphoreWait(gsm_semaphoreHandle, osWaitForever);
	 if(task3_flag){
		 task3_flag=0;
	  	 RM_LCD_Clear();
	 	  RM_LCD_PutStr("Sending SMS");
	 	  HAL_UART_Transmit(&huart2,(uint8_t*)"AT+CMGF=1\r\n", strlen("AT+CMGF=1\r\n"), 300);	 // AT command to set SMS text mode
	 	  osDelay(500);
	 	  sprintf(sms,"AT+CMGS=\"%s\"\r\n",monumber);
	 	  HAL_UART_Transmit(&huart2,(uint8_t*)sms, strlen(sms), 300);   // AT command to set the recipient phone number
	 	  osDelay(500);	 	  // Sending the actual SMS content (the link)
	 	  HAL_UART_Transmit(&huart2,(uint8_t*)link, strlen(link), 300);	 	  // Sending Ctrl+Z to indicate the end of the SMS
	 	  HAL_UART_Transmit(&huart2,(uint8_t*)"\x1A", 1, 300);	 	  // Wait for the GSM module to process the SMS
	 	  osDelay(500);  // You may need to adjust this delay based on your GSM module and network
		 	 RM_LCD_Clear();
		 	RM_LCD_PutStr(rtc);
	 	  RM_LCD_Goto(9,0);
	 	RM_LCD_PutStr("SMS");
	 	 RM_LCD_Goto(9,1);
	 	RM_LCD_PutStr("OK");
	 	// memset(link,'\0',1024);
	 //	task3_flag=0;
	  }*/
    osDelay(1);
  }
  /* USER CODE END GSM_Task */
}

/* USER CODE BEGIN Header_Configuration_mode */
/**
* @brief Function implementing the Task_4 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Configuration_mode */
void Configuration_mode(void const * argument)
{
  /* USER CODE BEGIN Configuration_mode */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END Configuration_mode */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM10 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM10) {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
