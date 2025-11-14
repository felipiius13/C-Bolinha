/* USER CODE BEGIN Header */

/**

******************************************************************************

* @file : main.c

* @brief : UART Simples (um caractere)

* @details : A ISR da UART recebe UM caractere (ex: '0', '1')

* e salva em uma variável global 'g_received_command'.

* O loop 'while(1)' lê essa variável e imprime

* uma resposta, com um delay para não travar o terminal.

******************************************************************************

*/

/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/

#include "main.h"

#include <stdio.h>

#include <string.h>

#include <stdbool.h> // Para usar o tipo 'bool'

#include <stdlib.h> // Para usar a função 'atoi' (converter string para int)



/* Private includes ----------------------------------------------------------*/

/* USER CODE BEGIN Includes */



#include "Utility.h"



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

/* USER CODE BEGIN PV */



// *** A VARIÁVEL GLOBAL DE COMANDO ***

// A ISR escreve aqui, o Main() lê aqui.

// Nota: '0' é o caractere ASCII 48.

volatile char g_received_command = '0'; // Começa com o comando '0' por padrão





/* USER CODE END PV */



/* Private function prototypes -----------------------------------------------*/

void SystemClock_Config(void); // Protótipo HAL

static void MX_GPIO_Init(void); // Protótipo HAL

static void USART1_Init(void);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */



/* Private user code ---------------------------------------------------------*/

/* USER CODE BEGIN 0 */



/**

* @brief Redireciona o 'printf' para a USART1.

* (Sem alterações)

*/

int _write(int file, char *ptr, int len)

{

int i;

for (i = 0; i < len; i++)

{

while (!(USART1->SR & USART_SR_TXE));

USART1->DR = (uint8_t)ptr[i];

}

while (!(USART1->SR & USART_SR_TC));

return len;

}



/**

* @brief Inicializa a USART1 com o baud rate de 250000.

* (Sem alterações)

*/

static void USART1_Init(void)

{

RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

RCC->APB2ENR |= RCC_APB2ENR_USART1EN;

GPIOA->MODER &= ~(GPIO_MODER_MODER9_Msk | GPIO_MODER_MODER10_Msk);

GPIOA->MODER |= (GPIO_MODER_MODER9_1 | GPIO_MODER_MODER10_1);

GPIOA->OTYPER &= ~(GPIO_OTYPER_OT9_Msk | GPIO_OTYPER_OT10_Msk);

GPIOA->OSPEEDR |= (GPIO_OSPEEDER_OSPEEDR9 | GPIO_OSPEEDER_OSPEEDR10);

GPIOA->PUPDR &= ~(GPIO_PUPDR_PUPD9_Msk | GPIO_PUPDR_PUPD10_Msk);

GPIOA->PUPDR |= (GPIO_PUPDR_PUPD9_0 | GPIO_PUPDR_PUPD10_0);

GPIOA->AFR[1] &= ~(GPIO_AFRH_AFSEL9_Msk | GPIO_AFRH_AFSEL10_Msk);

GPIOA->AFR[1] |= (7 << GPIO_AFRH_AFSEL9_Pos) | (7 << GPIO_AFRH_AFSEL10_Pos);

USART1->CR1 &= ~USART_CR1_UE;

USART1->BRR = 0x0150; // Para 250000 baud @ 84MHz

USART1->CR1 |= USART_CR1_TE | USART_CR1_RE;

USART1->CR1 &= ~USART_CR1_M;

USART1->CR1 |= USART_CR1_RXNEIE; // Habilita a interrupção de recepção

USART1->CR2 &= ~USART_CR2_STOP_Msk;

USART1->CR1 |= USART_CR1_UE;

}





/**

* @brief Rotina de Serviço de Interrupção (ISR) da USART1.

* @note SUPER SIMPLES: Apenas lê 1 caractere e o salva na

* variável global. Sem arrays, sem 'atoi', sem 'printf'.

*/

void USART1_IRQHandler(void)

{

if (USART1->SR & USART_SR_RXNE)

{

// 1. Lê o caractere (isso limpa o flag da interrupção)

char received_char = (char)(USART1->DR);



// 2. Verifica se é um comando válido ('0', '1', '2' ou '3')

if (received_char >= '0' && received_char <= '3')

{

// 3. Atualiza a variável global

g_received_command = received_char;

}

// Outros caracteres (como '\n') são ignorados.

}

}



/* USER CODE END 0 */



/**

* @brief The application entry point.

* @retval int

*/

int main(void)

{

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */



/* MCU Configuration--------------------------------------------------------*/



// REMOVIDAS as chamadas HAL que entram em conflito com o Utility_Init()

// HAL_Init();

// SystemClock_Config();

// MX_GPIO_Init();



/* USER CODE BEGIN 2 */



// Utility_Init() configura o Clock (para 84MHz) e o Timer (para Delay_us)

Utility_Init();



USART1_Init(); // Nossa própria USART1_Init



NVIC_EnableIRQ(USART1_IRQn);



// Envia uma mensagem de boas-vindas

printf("Sistema Simples Pronto!\r\n");

printf("Envie UM caractere: '0', '1', '2'.\r\n");

printf("(Nao precisa de Enter)\r\n");



GPIO_Clock_Enable(GPIOA);



GPIO_Pin_Mode(GPIOA, PIN_6, OUTPUT);



GPIO_Pin_Mode(GPIOA, PIN_7, OUTPUT);



GPIO_Pin_Mode(GPIOA, PIN_0, OUTPUT);
int pulso_baixo = 1200;

/* USER CODE END 2 */



/* Infinite loop */

/* USER CODE BEGIN WHILE */

while (1)

{

/* USER CODE END WHILE */



/* USER CODE BEGIN 3 */



// --- LÓGICA DE IMPRESSÃO DO 'while(1)' ---





if (g_received_command == '0')

{

for(int i = 1500; i >= pulso_baixo; i-=75) {

GPIO_Write_Pin(GPIOA, PIN_6, 1); // Pulso alto

Delay_us(pulso_baixo); // Tempo do pulso (largura)

GPIO_Write_Pin(GPIOA, PIN_6, 0); // Pulso baixo

Delay_us(20000-pulso_baixo);

GPIO_Write_Pin(GPIOA, PIN_7, 1); // Pulso alto

GPIO_Write_Pin(GPIOA, PIN_0, 1); // Pulso alto

Delay_us(1500); // Tempo do pulso (largura)

GPIO_Write_Pin(GPIOA, PIN_7, 0); // Pulso baixo

GPIO_Write_Pin(GPIOA, PIN_0, 0); // Pulso baixo

Delay_us(20000-1500);

}

}

else if (g_received_command == '1')

{

for(int i = 0; i < 10; i++) {

GPIO_Write_Pin(GPIOA, PIN_7, 1); // Pulso alto

Delay_us(pulso_baixo); // Tempo do pulso (largura)

GPIO_Write_Pin(GPIOA, PIN_7, 0); // Pulso baixo

Delay_us(20000-pulso_baixo);

GPIO_Write_Pin(GPIOA, PIN_6, 1); // Pulso alto

GPIO_Write_Pin(GPIOA, PIN_0, 1); // Pulso alto

Delay_us(1500); // Tempo do pulso (largura)

GPIO_Write_Pin(GPIOA, PIN_6, 0); // Pulso baixo

GPIO_Write_Pin(GPIOA, PIN_0, 0); // Pulso baixo

Delay_us(20000-1500);

}

}

else if (g_received_command == '2')

{

for(int i = 0; i < 10; i++) {

GPIO_Write_Pin(GPIOA, PIN_0, 1); // Pulso alto

Delay_us(pulso_baixo); // Tempo do pulso (largura)

GPIO_Write_Pin(GPIOA, PIN_0, 0); // Pulso baixo

Delay_us(20000-pulso_baixo);

GPIO_Write_Pin(GPIOA, PIN_6, 1); // Pulso alto

GPIO_Write_Pin(GPIOA, PIN_7, 1); // Pulso alto

Delay_us(1500); // Tempo do pulso (largura)

GPIO_Write_Pin(GPIOA, PIN_6, 0); // Pulso baixo

GPIO_Write_Pin(GPIOA, PIN_7, 0); // Pulso baixo

Delay_us(20000-1500);

}

}

else if (g_received_command == '3')

{

for(int i = 0; i < 10; i++) {

GPIO_Write_Pin(GPIOA, PIN_6, 1); // Pulso alto

GPIO_Write_Pin(GPIOA, PIN_7, 1); // Pulso alto

GPIO_Write_Pin(GPIOA, PIN_0, 1); // Pulso alto

Delay_us(1500); // Tempo do pulso (largura)

GPIO_Write_Pin(GPIOA, PIN_6, 0); // Pulso baixo

GPIO_Write_Pin(GPIOA, PIN_7, 0); // Pulso baixo

GPIO_Write_Pin(GPIOA, PIN_0, 0); // Pulso baixo

Delay_us(20000-1500);

}

}



// *** CRÍTICO ***

// Adiciona um atraso para não inundar (flood) o terminal.

// Sem isso, o 'while(1)' executa milhões de vezes por segundo.

}

/* USER CODE END 3 */

}



/**

* @brief System Clock Configuration

* @retval None

*/

void SystemClock_Config(void)

{

// Esta função é do HAL e NÃO está mais a ser chamada.

}



/**

* @brief GPIO Initialization Function

* @param None

* @retval None

*/

static void MX_GPIO_Init(void)

{

// Esta função é do HAL e NÃO está mais a ser chamada.

}



/* USER CODE BEGIN 4 */

/* USER CODE END 4 */



/**

* @brief This function is executed in case of error occurrence.

* @retval None

*/

void Error_Handler(void)

{

/* USER CODE BEGIN Error_Handler_Debug */

while(1)

{

// Loop infinito em caso de erro

}

/* USER CODE END Error_Handler_Debug */

}



#ifdef USE_FULL_ASSERT

/**

* @brief Reports the name of the source file and the source line number

* where the assert_param error has occurred.

* @param file: pointer to the source file name

* @param line: assert_param error line source number

* @retval None

*/

void assert_failed(uint8_t *file, uint32_t line)

{

/* USER CODE BEGIN 6 */

/* USER CODE END 6 */

}

#endif /* USE_FULL_ASSERT */
