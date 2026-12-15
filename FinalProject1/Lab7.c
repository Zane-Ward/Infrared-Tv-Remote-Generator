#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "wait.h"

#define GPIOBTXMASK 0x2
#define GPIOBRXMASK 0x1
#define GPIO_INPUT       (*((volatile uint32_t *)(0x42000000 + (0x400053FC-0x40000000)*32 + 1*4)))
#define PB6 0x40
#define PB7 0x80

 void initgpiob(){
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R1;
    _delay_cycles(3);
    GPIO_PORTB_DIR_R |= GPIOBTXMASK;
    GPIO_PORTB_DIR_R &= ~(GPIOBRXMASK);
    GPIO_PORTB_PDR_R &= ~(GPIOBRXMASK);
    GPIO_PORTB_PUR_R &= ~(GPIOBRXMASK);
    GPIO_PORTB_DEN_R = GPIOBRXMASK | GPIOBTXMASK;
    GPIO_PORTB_IS_R &= ~(GPIOBRXMASK);
    GPIO_PORTB_IBE_R &= ~(GPIOBRXMASK);
    GPIO_PORTB_IEV_R &= ~(GPIOBRXMASK);    // falling edge
    GPIO_PORTB_ICR_R |= GPIOBRXMASK;   // clear it
    GPIO_PORTB_IM_R |= GPIOBRXMASK;    // arm interrupt
    NVIC_EN0_R |= 0x2;
    NVIC_PRI0_R |= 0xE000;

}

 //GPIO RX OPERATIONS
 int nowticks = 0;
 int prevticks = 0;
 int bitnumrx = 0;
 int bitcount = 0;
 int rxint = 0;
 char tempchar;
 int waitcheck = 1;

 void timerstop(){
     nowticks = 0;
     prevticks = 0;
     waitcheck = 1;
     bitnumrx = 0;
     bitcount = 0;
     TIMER0_ICR_R |= 0x1;
     GPIO_PORTB_ICR_R |= GPIOBRXMASK;
 }

 void gpiorxcall(){
     if(!(TIMER0_CTL_R)){
     TIMER0_CTL_R |= TIMER_CTL_TAEN;
     }
     nowticks = TIMER0_TAV_R;
     waitcheck = waitcheck ^ 1;
     if(waitcheck == 0){
         if(((prevticks - nowticks) >= 52000) && (bitcount >= 2)) bitnumrx += (1 << (bitcount - 2));
         bitcount++;
     }
     prevticks = nowticks;
     GPIO_PORTB_ICR_R |= GPIOBRXMASK;
 }

 // GPIO TX OPERATIONS
 int txbitcount = 0;
 int begintimer = 0;
 int signal = 0;
 int timerend = 0;

 void timer1op(){
     TIMER1_ICR_R = 1;
     GPIO_INPUT = 0;
     if(timerend == 1){
          txbitcount = 0;
          begintimer = 0;
          signal = 0;
          timerend = 0;
     }
     else{
         if(begintimer == 0) {
             TIMER1_TAILR_R = 20000 - 1;
             begintimer++;
         }
         TIMER2_CTL_R |= TIMER_CTL_TAEN;
     }

}

 void timer2op(){
     TIMER2_ICR_R = 1;
     GPIO_INPUT = 1;
     txbitcount++;
     if(txbitcount == 33){
         timerend = 1;
     }
     else{
         if(signal & 1<<txbitcount) TIMER2_TAILR_R = 64000 - 1;
         else TIMER2_TAILR_R = 20000 - 1;
     }
     TIMER1_CTL_R |= TIMER_CTL_TAEN;
 }

 void putsignal(int c){
     signal = c;
     TIMER1_TAILR_R = 368000 - 1;
     TIMER2_TAILR_R = 180000 - 1;
     GPIO_INPUT = 1;
     TIMER1_CTL_R |= TIMER_CTL_TAEN;
 }
 void inittimer0(){
     SYSCTL_RCGCTIMER_R |= (SYSCTL_RCGCTIMER_R0);
     waitMicrosecond(3);
     TIMER0_CTL_R &= ~TIMER_CTL_TAEN;//TIMER0_CTL_R &= ~TIMER_CTL_TAEN;
     TIMER0_CFG_R = 0;    // default is a 32 bit timer
 //    TIMER0_CFG_R &= ~TIMER_CFG_M;  // default is a 32 bit timer
     TIMER0_CFG_R |= TIMER_CFG_32_BIT_TIMER;
//     TIMER0_CFG_R |= TIMER_CFG_16_BIT;
     TIMER0_TAMR_R |= TIMER_TAMR_TAMR_1_SHOT;
//     TIMER0_TAMR_R |= TIMER_TAMR_TAMR_PERIOD;
     //TIMER0_TAMR_R |= TIMER_TAMR_TACDIR;     // direction up
     TIMER0_TAMR_R &= ~TIMER_TAMR_TACDIR;  // direction down
     TIMER0_TAILR_R = 4800000 - 1;  // use in count down mode B timer
     TIMER0_IMR_R = TIMER_IMR_TATOIM;
     NVIC_EN0_R |= (0x1 << 19);
     NVIC_PRI4_R |= (0x7 << 29);
 }

 void inittimer1(){
     SYSCTL_RCGCTIMER_R |= (SYSCTL_RCGCTIMER_R1);
     waitMicrosecond(3);
     TIMER1_CTL_R &= ~TIMER_CTL_TAEN;//TIMER0_CTL_R &= ~TIMER_CTL_TAEN;
     TIMER1_CFG_R = 0;    // default is a 32 bit timer
 //    TIMER0_CFG_R &= ~TIMER_CFG_M;  // default is a 32 bit timer
     TIMER1_CFG_R |= TIMER_CFG_32_BIT_TIMER;
//     TIMER1_CFG_R |= TIMER_CFG_16_BIT;
     TIMER1_TAMR_R |= TIMER_TAMR_TAMR_1_SHOT;
//     TIMER1_TAMR_R |= TIMER_TAMR_TAMR_PERIOD;
     //TIMER0_TAMR_R |= TIMER_TAMR_TACDIR;     // direction up
     TIMER1_TAMR_R &= ~TIMER_TAMR_TACDIR;  // direction down
     TIMER1_TAILR_R = 4800000 - 1;  // use in count down mode B timer
     TIMER1_IMR_R = TIMER_IMR_TATOIM;
     NVIC_EN0_R |= (0x1 << 21);
     NVIC_PRI5_R |= (0xC000);
 }

 void inittimer2(){
     SYSCTL_RCGCTIMER_R |= (SYSCTL_RCGCTIMER_R2);
     waitMicrosecond(3);
     TIMER2_CTL_R &= ~TIMER_CTL_TAEN;//TIMER0_CTL_R &= ~TIMER_CTL_TAEN;
     TIMER2_CFG_R = 0;    // default is a 32 bit timer
 //    TIMER0_CFG_R &= ~TIMER_CFG_M;  // default is a 32 bit timer
     TIMER2_CFG_R |= TIMER_CFG_32_BIT_TIMER;
//     TIMER2_CFG_R |= TIMER_CFG_16_BIT;
     TIMER2_TAMR_R |= TIMER_TAMR_TAMR_1_SHOT;
//     TIMER2_TAMR_R |= TIMER_TAMR_TAMR_PERIOD;
     //TIMER0_TAMR_R |= TIMER_TAMR_TACDIR;     // direction up
     TIMER2_TAMR_R &= ~TIMER_TAMR_TACDIR;  // direction down
     TIMER2_TAILR_R = 4800000 - 1;  // use in count down mode B timer
     TIMER2_IMR_R = TIMER_IMR_TATOIM;
     NVIC_EN0_R |= (0x1 << 23);
     NVIC_PRI5_R |= (0x7 << 29);
 }

 void initpwm(){
         // Configure HW to work with 16 MHz XTAL, PLL enabled, sysdivider of 5, creating system clock of 40 MHz
    SYSCTL_RCC_R = SYSCTL_RCC_XTAL_16MHZ | SYSCTL_RCC_OSCSRC_MAIN
            | SYSCTL_RCC_USESYSDIV | (4 << SYSCTL_RCC_SYSDIV_S);

    // Enable the modules.
    SYSCTL_RCGCPWM_R |= SYSCTL_RCGCPWM_R0;
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGC2_GPIOB;
    _delay_cycles(3);

    /*
     3. In the GPIO module, enable the appropriate pins for their alternate function using the
     GPIOAFSEL register. To determine which GPIOs to configure, see Table 23-4 on page 1344.
     */

    GPIO_PORTB_AFSEL_R |= PB6 | PB7;
    GPIO_PORTB_ODR_R &= ~(PB6 | PB7);       //    disable open drain on PB6, PB7
    GPIO_PORTB_DEN_R |= PB6 | PB7;          //    enable digital I/O on PB6, PB7
    GPIO_PORTB_AMSEL_R &= ~(PB6 | PB7);     //    disable analog function on PB6, PB7

    GPIO_PORTB_PCTL_R &= ~(GPIO_PCTL_PB6_M | GPIO_PCTL_PB7_M);
    GPIO_PORTB_PCTL_R |= GPIO_PCTL_PB6_M0PWM0 | GPIO_PCTL_PB7_M0PWM1;

    // Clear PWM clock
    SYSCTL_RCC_R &= ~SYSCTL_RCC_PWMDIV_M;

    // system clock is 40 MHZ
    SYSCTL_RCC_R |= SYSCTL_RCC_USEPWMDIV | SYSCTL_RCC_PWMDIV_8;

    // Disable PWM0
    PWM0_0_CTL_R = 0x0;

    //  could have just set it to 0, instead of all this
    PWM0_0_GENA_R &= ~(PWM_0_GENA_ACTCMPBD_M | PWM_0_GENA_ACTCMPBU_M
            | PWM_0_GENA_ACTCMPAD_M | PWM_0_GENA_ACTCMPAU_M
            | PWM_0_GENA_ACTZERO_M | PWM_0_GENA_ACTLOAD_M);

    PWM0_0_GENA_R = PWM_0_GENA_ACTCMPAD_ONE | PWM_0_GENA_ACTLOAD_ZERO;

    // 10  mhz clock
    // 15 kkhz period

    PWM0_0_LOAD_R = 130;
    PWM0_0_CMPA_R = 40;


    // enable outputs

    PWM0_ENABLE_R |= PWM_ENABLE_PWM0EN;
    // CTL_MODE = 1 count up/down, 0 = count down
    PWM0_0_CTL_R |= PWM_0_CTL_ENABLE; //  |PWM_0_CTL_MODE; // start PWM0 Generator 0
 }

 int tempint;
int main(void)
{

    initgpiob();
    inittimer0();
    inittimer1();
    inittimer2();
    initpwm();
    tempint = -150406396;

//    while(1);
    GPIO_INPUT = 1;
    while (1){
        putsignal(tempint);
        waitMicrosecond(100000);
    }
    return 0;

}
