#ifndef MCAL_TIMER_TIMER_PRIVATE_H_
#define MCAL_TIMER_TIMER_PRIVATE_H_

/* TCCR0 Bits */
#define TCCR0_CS00      0
#define TCCR0_CS01      1
#define TCCR0_CS02      2
#define TCCR0_WGM01     3
#define TCCR0_COM00     4
#define TCCR0_COM01     5
#define TCCR0_WGM00     6
#define TCCR0_FOC0      7

/* TCCR1A Bits */
#define TCCR1A_WGM10    0
#define TCCR1A_WGM11    1
#define TCCR1A_FOC1B    2
#define TCCR1A_FOC1A    3
#define TCCR1A_COM1B0   4
#define TCCR1A_COM1B1   5
#define TCCR1A_COM1A0   6
#define TCCR1A_COM1A1   7

/* TCCR1B Bits */
#define TCCR1B_CS10     0
#define TCCR1B_CS11     1
#define TCCR1B_CS12     2
#define TCCR1B_WGM12    3
#define TCCR1B_WGM13    4
#define TCCR1B_ICES1    6
#define TCCR1B_ICNC1    7

/* TCCR2 Bits */
#define TCCR2_CS20      0
#define TCCR2_CS21      1
#define TCCR2_CS22      2
#define TCCR2_WGM21     3
#define TCCR2_COM20     4
#define TCCR2_COM21     5
#define TCCR2_WGM20     6
#define TCCR2_FOC2      7

/* TIMSK Bits */
#define TIMSK_TOIE0     0
#define TIMSK_OCIE0     1
#define TIMSK_TOIE1     2
#define TIMSK_OCIE1B    3
#define TIMSK_OCIE1A    4
#define TIMSK_TICIE1    5
#define TIMSK_TOIE2     6
#define TIMSK_OCIE2     7

/* TIFR Bits */
#define TIFR_TOV0       0
#define TIFR_OCF0       1
#define TIFR_TOV1       2
#define TIFR_OCF1B      3
#define TIFR_OCF1A      4
#define TIFR_ICF1       5
#define TIFR_TOV2       6
#define TIFR_OCF2       7

/* Prescaler Masks */
#define TIMER_PRESCALER_MASK   0x07

/* OC Pin Config */
#define OC0_PORT    PORTB_ID
#define OC0_PIN     3
#define OC1A_PORT   PORTD_ID
#define OC1A_PIN    5
#define OC1B_PORT   PORTD_ID
#define OC1B_PIN    4
#define OC2_PORT    PORTD_ID
#define OC2_PIN     7

/* Magic numbers */
#define TIMER_MAX_8BIT      255
#define TIMER_MAX_16BIT     65535
#define TIMER_DUTY_MAX      100
#define TIMER_CALLBACK_SIZE 3
#define TIMER_OVF_INDEX     0
#define TIMER_CTC_INDEX     1

/* ISR Vector Numbers */
#define TIMER2_COMP_VECT    4
#define TIMER2_OVF_VECT     5
#define TIMER1_CAPT_VECT    6
#define TIMER1_COMPA_VECT   7
#define TIMER1_COMPB_VECT   8
#define TIMER1_OVF_VECT     9
#define TIMER0_COMP_VECT    10
#define TIMER0_OVF_VECT     11

#endif /* MCAL_TIMER_TIMER_PRIVATE_H_ */
