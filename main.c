#include <msp430.h> 
#include <stdint.h>
#include "function.h"


/**
 * @brief Timer period
 *
 * Timer is clocked by ACLK (32768Hz).
 * We want ~5ms period, so use 163 for CCR0
 */
#define TB0_PERIOD      256
#define TA1_PERIOD      (164)    //5ms
#define TA0_PERIOD      (24576)  //3s
#define TA2_PERIOD      (327)    //10ms

volatile uint16_t ad_result = 0;
volatile uint8_t disp1 = 0;
volatile uint8_t disp2 = 0;

uint8_t pw_ch1 = 6;
uint8_t pw_ch2 = 9;

uint8_t lock_flag = 0;

/**
 * @brief Main function
 *
 * Peripheral initialization. USCI_A1 is used in UART mode
 * for transfer of ADC12 conversion result.
 */
int main(void)
{
    WDTCTL = WDTPW | WDTHOLD;       // Stop watchdog timer

    //init button s3
    P1REN |= BIT4;              // enable pull up/down
    P1OUT |= BIT4;              // set pull up
    P1DIR &= ~BIT4;             // configure P1.4 as in
    P1IES |= BIT4;              // interrupt on falling edge
    P1IFG &= ~BIT4;             // clear flag
    P1IE  |= BIT4;              // enable interrupt

    //init diodes
    P2OUT &= ~ (BIT4 | BIT5);
    P2DIR |= BIT4 | BIT5;

    // sevenseg 1
    P7DIR |= BIT0;              // set P7.0 as out (SEL1)
    P7OUT |= BIT0;             // disable display 1
    // sevenseg 2
    P6DIR |= BIT4;              // set P6.4 as out (SEL2)
    P6OUT |= BIT4;              // disable display 2

    // a,b,c,d,e,f,g
    P2DIR |= BIT6 | BIT3;              // configure P2.3 and P2.6 as out
    P3DIR |= BIT7;                     // configure P3.7 as out
    P4DIR |= BIT3 | BIT0;              // configure P4.0 and P4.3 as out
    P8DIR |= BIT2 | BIT1;              // configure P8.1 and P8.2 as out

    // configure timer B0 for ADC
    TB0CCR0 = TB0_PERIOD/2 - 1;       // init pwm period
    // timer is in compare mode with active OUT signal
    TB0CCTL0 = OUTMOD_4;        // outmode is Reset/Set
                                // CCR2 value defines the pulse width
    TB0CTL |= TBSSEL__ACLK + ID__8 + MC__UP;

    // configure ADC
    P6SEL |= BIT0;              // set pin P6.0 as alternate function - A0 analog
                                // this is pot2 potentiometer
    ADC12CTL0 &= ~ADC12ENC;     // disable ADC before configuring
    /* 32 cycles for sampling, ref voltage is set by REF module, ADC ON */
    ADC12CTL0 |= ADC12ON + ADC12REFON + ADC12REF2_5V;
    ADC12CTL1 |= ADC12SHS_2 + ADC12SSEL_0 + ADC12CONSEQ_2; // start address ADC12MEM0, SC starts conversion
                                         // repeat single channel conversion, SMCLK clock
                                         // S&H pulse mode triggered by ADC12SC and
                                         // SAMPCON sourced from the sampling timer
    ADC12CTL2 |= ADC12RES_2;   // 12 bit conversion result
    ADC12MCTL0 |= ADC12INCH_0;   //reference AVCC and AVSS, channel A0
    ADC12CTL0 |= ADC12ENC;      // enable ADC12
    ADC12IE |= ADC12IE0;        // enable interrupt when MEM0 is written

    REFCTL0 |= REFMSTR;         //start reference

    // init TA1 as compare in up mode
    //this timer will be used for 7seg display multiplexing
    TA1CCR0 = TA1_PERIOD;     // set timer period in CCR0 register
    TA1CCTL0 = CCIE;            // enable interrupt for TA10CCR0
    TA1CTL = TASSEL__ACLK | MC__UP; //clock select and up mode

    //initialize TA0, initially off
    //this timer will be used as a 3s timer
    TA0CCR0 = TA0_PERIOD;     // set timer period in CCR0 register
    TA0CCTL0 = CCIE;            // enable interrupt for TA10CCR0
    TA0CTL = TASSEL__ACLK | ID__4; //clock select and up mode

    //timer 2 init used for debouncing
    TA2CCR0 = TA2_PERIOD;
    TA2CCTL0 = CCIE;
    TA2CTL = TASSEL__ACLK;

    __enable_interrupt();           // GIE

    while(1){}
}

void __attribute__ ((interrupt(PORT1_VECTOR))) P1ISR (void)
{

    if ((P1IFG & BIT4) != 0) {       // check if P1.4 flag is set
        P1IE  &= ~BIT4;             //disable P1.4 interrupts temporarily
        TA2CTL |= MC__UP;

        P1IFG &= ~BIT4;             // clear P1.4 flag
    }
}

void __attribute__ ((interrupt(TIMER0_A0_VECTOR))) T0CCR0ISR (void)
{
    P2OUT &= ~ (BIT4 | BIT5); //set diodes to 0

    ADC12CTL0 |= ADC12ENC; //enable ADC
    P1IE  |= BIT4; //enable button interrupt

    lock_flag = 0;

    TA0CTL &= ~MC__UP; //stop timer

    return;
}

void __attribute__ ((interrupt(TIMER2_A0_VECTOR ))) T2CCR0ISR (void)
{
    P1IE  |= BIT4;
    if((P1IN & BIT4) == 0) {

        if(lock_flag == 0) {
            lock_flag = 1; //lock_flag denotes which state of the program we are in
            //lock_flag == 0 means we're picking the first digit
            //lock flag == 1 means we're picking the second digit

        }
        else { //lock_flag == 1, we set lock_flag to 0, disable ADC and S3 interrupts temporarily, and check for entered pw validity

            ADC12CTL0 &= ~ADC12ENC; //disable ADC
            P1IE  &= ~BIT4;         //disable button interrupt

            if ((disp1 == pw_ch1) && (disp2 == pw_ch2)) { //pw check
                P2OUT |= BIT4;
            } else {
                P2OUT |= BIT5;
            }

            TA0CTL |= MC__UP; //start timer A0 (3 second timer)
        }
    }
    TA2CTL &= ~ MC__UP;

    return;
}


/*void __attribute__ ((interrupt(TIMER1_A0_VECTOR))) T1CCR0ISR (void)
{
    static uint8_t current_digit = 0;

    if (current_digit == 1)
    {
        P6OUT |= BIT4;          // turn off SEL2
        WriteLed(disp1);    // define seg a..g
        P7OUT &= ~BIT0;         // turn on SEL1
    }
    else if (current_digit == 0)
    {
        P7OUT |= BIT0;
        WriteLed(disp2);
        P6OUT &= ~BIT4;
    }
    current_digit = (current_digit + 1) & 0x01;

    return;
}*/


void __attribute__ ((interrupt(ADC12_VECTOR))) ADC12ISR (void)
{
    switch (ADC12IV)
    {
    case ADC12IV_ADC12IFG0:

        ad_result = ADC12MEM0;
        //ad_result = (ad_result >> 8) & 0x0f;
        ad_result = ad_result/420;

        if (lock_flag == 0) {
            disp1 = ad_result;
        }
        else {
            disp2 = ad_result;
        }

        break;
    default:
        break;
    }
}
