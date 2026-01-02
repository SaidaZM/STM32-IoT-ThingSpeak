/************************************************************
 * Project : STM32 IoT – ADC + DMA + ESP8266 + ThingSpeak
 * MCU     : STM32F4xx
 * Author  : Saida Zmitri (corrected)
 ************************************************************/

#include "stm32f4xx.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* ===================== CONFIG ===================== */
#define WIFI_SSID           "YOUR_WIFI_SSID"
#define WIFI_PASSWORD       "YOUR_WIFI_PASSWORD"
#define THINGSPEAK_API_KEY  "YOUR_API_KEY"

/* ===================== GLOBALS ===================== */
uint16_t ADC_VALUE[3];
volatile uint8_t DMA_Ready = 0;

/* ===================== SIMPLE DELAY ===================== */
void delay_ms(uint32_t ms)
{
    for(uint32_t i=0;i<ms*4000;i++) __NOP();
}

/* ===================== TIMER 2 (ADC TRIGGER) ===================== */
void TIM2_Config(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    TIM2->PSC = 16000 - 1;   // 1 kHz
    TIM2->ARR = 2000 - 1;    // 2 seconds

    TIM2->CR2 |= TIM_CR2_MMS_1; // TRGO on update
    TIM2->EGR |= TIM_EGR_UG;
    TIM2->CR1 |= TIM_CR1_CEN;
}

/* ===================== ADC1 CONFIG ===================== */
void ADC1_Config(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    /* PA1 PA2 PA3 analog */
    GPIOA->MODER |= (3<<(2*1)) | (3<<(2*2)) | (3<<(2*3));

    /* ADC prescaler */
    ADC->CCR |= ADC_CCR_ADCPRE_0; // PCLK2 / 4

    /* 3 conversions */
    ADC1->SQR1 = (2 << 20);
    ADC1->SQR3 = (1<<0) | (2<<5) | (3<<10);

    /* Sampling time */
    ADC1->SMPR2 =
        (7<<(3*1)) |
        (7<<(3*2)) |
        (7<<(3*3));

    ADC1->CR1 |= ADC_CR1_SCAN;
    ADC1->CR2 |= ADC_CR2_DMA | ADC_CR2_DDS;
    ADC1->CR2 |= ADC_CR2_EXTEN_0;     // Rising edge
    ADC1->CR2 |= (6 << 24);           // TIM2 TRGO
    ADC1->CR2 |= ADC_CR2_ADON;
}

/* ===================== DMA2 STREAM0 ===================== */
void DMA2_Stream0_Config(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;

    DMA2_Stream0->CR = 0;
    while (DMA2_Stream0->CR & DMA_SxCR_EN);

    DMA2_Stream0->PAR  = (uint32_t)&ADC1->DR;
    DMA2_Stream0->M0AR = (uint32_t)ADC_VALUE;
    DMA2_Stream0->NDTR = 3;

    DMA2_Stream0->CR =
        (0 << DMA_SxCR_CHSEL_Pos) | // Channel 0
        DMA_SxCR_MINC |
        DMA_SxCR_CIRC |
        DMA_SxCR_MSIZE_0 |
        DMA_SxCR_PSIZE_0 |
        DMA_SxCR_TCIE;

    DMA2_Stream0->CR |= DMA_SxCR_EN;
    NVIC_EnableIRQ(DMA2_Stream0_IRQn);
}

/* ===================== USART3 (ESP8266) ===================== */
void USART3_Config(uint32_t baud)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART3EN;

    GPIOB->MODER |= (2<<(2*10)) | (2<<(2*11));
    GPIOB->AFR[1] |= (7<<(4*2)) | (7<<(4*3));

    USART3->BRR = (SystemCoreClock/2) / baud;
    USART3->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void USART3_SendChar(char c)
{
    while (!(USART3->SR & USART_SR_TXE));
    USART3->DR = c;
}

void USART3_SendString(char *s)
{
    while (*s) USART3_SendChar(*s++);
}

/* ===================== ESP8266 ===================== */
void ESP_SendCmd(char *cmd)
{
    USART3_SendString(cmd);
    USART3_SendString("\r\n");
    delay_ms(2000);
}

void ESP_Init(void)
{
    ESP_SendCmd("AT");
    ESP_SendCmd("AT+CWMODE=1");
    ESP_SendCmd("AT+CWQAP");

    char cmd[100];
    sprintf(cmd,"AT+CWJAP=\"%s\",\"%s\"",WIFI_SSID,WIFI_PASSWORD);
    ESP_SendCmd(cmd);
}

/* ===================== SEND TO THINGSPEAK ===================== */
void Send_To_ThingSpeak(void)
{
    char http[256];
    char cmd[50];

    sprintf(http,
        "GET /update?api_key=%s&field1=%d&field2=%d&field3=%d HTTP/1.1\r\n"
        "Host: api.thingspeak.com\r\n"
        "Connection: close\r\n\r\n",
        THINGSPEAK_API_KEY,
        ADC_VALUE[0],
        ADC_VALUE[1],
        ADC_VALUE[2]);

    ESP_SendCmd("AT+CIPSTART=\"TCP\",\"api.thingspeak.com\",80");

    sprintf(cmd,"AT+CIPSEND=%d", strlen(http));
    ESP_SendCmd(cmd);

    USART3_SendString(http);
}

/* ===================== MAIN ===================== */
int main(void)
{
    TIM2_Config();
    ADC1_Config();
    DMA2_Stream0_Config();
    USART3_Config(9600);

    ESP_Init();

    while (1)
    {
        if (DMA_Ready)
        {
            Send_To_ThingSpeak();
            DMA_Ready = 0;

            delay_ms(15000); // ThingSpeak limit
        }
    }
}

/* ===================== IRQ ===================== */
void DMA2_Stream0_IRQHandler(void)
{
    if (DMA2->LISR & DMA_LISR_TCIF0)
    {
        DMA2->LIFCR |= DMA_LIFCR_CTCIF0;
        DMA_Ready = 1;
    }
}
