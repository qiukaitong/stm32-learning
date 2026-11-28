#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"
#include "./SYSTEM/usart/usart.h"
#include "./BSP/LED/led.h"

	
	
		
		
		
	
	
int main(void)
{
	GPIO_InitTypeDef gpio_init_struct;
	
	 HAL_Init();                                 /* ≥ı ºªØHALø‚ */
   sys_stm32_clock_init(RCC_PLL_MUL9);         /* …Ë÷√ ±÷”,72M */
   delay_init(72);
	
		LED0_GPIO_CLK_ENABLE();
		LED1_GPIO_CLK_ENABLE();
    
	gpio_init_struct.Pin = LED0_GPIO_PIN;
		gpio_init_struct.Mode = GPIO_MODE_OUTPUT_PP;
		gpio_init_struct.Pull = GPIO_PULLDOWN;
		gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;
		HAL_GPIO_Init(LED0_GPIO_PORT,&gpio_init_struct);
		gpio_init_struct.Pin = LED1_GPIO_PIN;
		HAL_GPIO_Init(LED1_GPIO_PORT,&gpio_init_struct);
		
		LED0(1);
		LED1(1);

	
	
    
    while(1)
    {
        LED0(0);                                /* LED0 ¡¡ */
        LED1(1);                                /* LED1 √ */
        delay_ms(200);
        LED0(1);                                /* LED0 √ */
        LED1(0);                                /* LED1 ¡¡ */
        delay_ms(500);
    }
	}

