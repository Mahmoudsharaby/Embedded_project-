#ifndef MCAL_TIMER_TIMER_CONFIG_H_
#define MCAL_TIMER_TIMER_CONFIG_H_

/* Prescaler Options */
/*  Timer0 / Timer1 prescaler values:
 *  1 = No prescaler (clk/1)
 *  2 = clk/8
 *  3 = clk/64
 *  4 = clk/256
 *  5 = clk/1024
 */
#define TIMER01_PRESCALER_1       1
#define TIMER01_PRESCALER_8       2
#define TIMER01_PRESCALER_64      3
#define TIMER01_PRESCALER_256     4
#define TIMER01_PRESCALER_1024    5

/*  Timer2 prescaler values:
 *  1 = No prescaler (clk/1)
 *  2 = clk/8
 *  3 = clk/32
 *  4 = clk/64
 *  5 = clk/128
 *  6 = clk/256
 *  7 = clk/1024
 */
#define TIMER2_PRESCALER_1        1
#define TIMER2_PRESCALER_8        2
#define TIMER2_PRESCALER_32       3
#define TIMER2_PRESCALER_64       4
#define TIMER2_PRESCALER_128      5
#define TIMER2_PRESCALER_256      6
#define TIMER2_PRESCALER_1024     7

#endif /* MCAL_TIMER_TIMER_CONFIG_H_ */
