#define RCC_APB1EN1 (*(volatile unsigned int*)(0x40021058))//Flash i Timer
#define RCC_AHB2EN  (*(volatile unsigned int*)(0x4002104C))//GPIO

#define GPIOC_MODER (*(volatile unsigned int*)(0x48000800))
#define GPIOC_ODR   (*(volatile unsigned int*)(0x48000814))
#define GPIOC_PUDR  (*(volatile unsigned int*)(0x4800080C))
#define GPIOC_IDR   (*(volatile unsigned int*)(0x48000810))

#define NIVC_ISER1 (*(volatile unsigned int*)(0xE000E104))

#define TIM6_CR1   (*(volatile unsigned int*)(0x40001000))
#define TIM6_DIER  (*(volatile unsigned int*)(0x4000100C))
#define TIM6_SR    (*(volatile unsigned int*)(0x40001010))
#define TIM6_PSC   (*(volatile unsigned int*)(0x40001028))
#define TIM6_ARR   (*(volatile unsigned int*)(0x4000102C))

volatile int pushed = 0;
volatile int led = 0;
volatile int counter = 0;
int main(void)
{
	RCC_APB1EN1 |= (1U << 4);
	RCC_AHB2EN  |= (1U << 2);

	GPIOC_MODER &= ~(15U << 26);
	GPIOC_MODER |=  (1U << 26);
	GPIOC_PUDR  &= ~(3U << 28);
	GPIOC_PUDR  |= (1U << 28);

	TIM6_DIER   |=  (1U << 0);
	TIM6_PSC    =   15999;
	TIM6_ARR    =   20;
	TIM6_CR1    |=  (1U << 0);

	NIVC_ISER1  |= (1U << 22);

   while(1)
   {

   }
}
void TIM6_DACUNDER_IRQHandler(void)
{
	TIM6_SR = 0;
	if(((GPIOC_IDR & (1U << 14)) == 0) && (pushed == 0))
	{
		pushed = 1;
		led = !led;

	}
	else if(((GPIOC_IDR & (1U << 14)) != 0) && (pushed == 1))
	{
		pushed = 0;

	}
	if(led)
	{
		counter++;
		if(counter == 15)
		{
			GPIOC_ODR ^= (1U << 13);
			counter = 0;
		}

	}
	else
	{

		GPIOC_ODR &= ~(1U << 13);
		counter = 0;
	}

}
