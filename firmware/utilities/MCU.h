#ifndef MCU_H_
#define MCU_H_

/* ---------- PORT A Registers ---------- */
#define PORTA   (*(volatile u8 *)0x3B)
#define DDRA    (*(volatile u8 *)0x3A)
#define PINA    (*(volatile u8 *)0x39)

/* ---------- PORT B Registers ---------- */
#define PORTB   (*(volatile u8 *)0x38)
#define DDRB    (*(volatile u8 *)0x37)
#define PINB    (*(volatile u8 *)0x36)

/* ---------- PORT C Registers ---------- */
#define PORTC   (*(volatile u8 *)0x35)
#define DDRC    (*(volatile u8 *)0x34)
#define PINC    (*(volatile u8 *)0x33)

/* ---------- PORT D Registers ---------- */
#define PORTD   (*(volatile u8 *)0x32)
#define DDRD    (*(volatile u8 *)0x31)
#define PIND    (*(volatile u8 *)0x30)
/* Interrupts */
#define MCUCR *((volatile u8*)0x55)
#define MCUCSR *((volatile u8*)0x54)
#define GICR *((volatile u8*)0x5B)
#define GIFR *((volatile u8*)0x5A)
#define SREG *((volatile u8*)0x5F)

/* ADC */
#define ADMUX *((volatile u8*)0x27)
#define ADCSRA *((volatile u8*)0x26)
#define ADCL *((volatile u8*)0x24)
#define ADCH *((volatile u8*)0x25)
#define ADC_DATA *((volatile u16*)0x24)
/* Timer0 Registers */
#define TCCR0   (*(volatile u8 *)0x53)
#define TCNT0   (*(volatile u8 *)0x52)
#define OCR0    (*(volatile u8 *)0x5C)

/* Timer1 Registers */
#define TCCR1A  (*(volatile u8 *)0x4F)
#define TCCR1B  (*(volatile u8 *)0x4E)
#define TCNT1H  (*(volatile u8 *)0x4D)
#define TCNT1L  (*(volatile u8 *)0x4C)
#define TCNT1   (*(volatile u16 *)0x4C)
#define OCR1AH  (*(volatile u8 *)0x4B)
#define OCR1AL  (*(volatile u8 *)0x4A)
#define OCR1A   (*(volatile u16 *)0x4A)
#define OCR1BH  (*(volatile u8 *)0x49)
#define OCR1BL  (*(volatile u8 *)0x48)
#define OCR1B   (*(volatile u16 *)0x48)
#define ICR1H   (*(volatile u8 *)0x47)
#define ICR1L   (*(volatile u8 *)0x46)
#define ICR1    (*(volatile u16 *)0x46)

/* Timer2 Registers */
#define TCCR2   (*(volatile u8 *)0x45)
#define TCNT2   (*(volatile u8 *)0x44)
#define OCR2    (*(volatile u8 *)0x43)

/* Timer Shared Registers */
#define TIMSK   (*(volatile u8 *)0x59)
#define TIFR    (*(volatile u8 *)0x58)

/* WDT Registers */
#define WDTCR   (*(volatile u8 *)0x41)

/* UART Registers */
#define UDR     (*(volatile u8 *)0x2C)
#define UCSRA   (*(volatile u8 *)0x2B)
#define UCSRB   (*(volatile u8 *)0x2A)
#define UCSRC   (*(volatile u8 *)0x40)
#define UBRRH   (*(volatile u8 *)0x40)
#define UBRRL   (*(volatile u8 *)0x29)

/* SPI Registers */
#define SPCR    (*(volatile u8 *)0x2D)
#define SPSR    (*(volatile u8 *)0x2E)
#define SPDR    (*(volatile u8 *)0x2F)

/* TWI Registers */
#define TWBR    (*(volatile u8 *)0x20)
#define TWSR    (*(volatile u8 *)0x21)
#define TWAR    (*(volatile u8 *)0x22)
#define TWDR    (*(volatile u8 *)0x23)
#define TWCR    (*(volatile u8 *)0x56)

/* Analog comparator / special function */
#define ACSR    (*(volatile u8 *)0x28)
#define SFIOR   (*(volatile u8 *)0x50)

/* Internal EEPROM Registers */
#define EEARH   (*(volatile u8 *)0x3F)
#define EEARL   (*(volatile u8 *)0x3E)
#define EEDR    (*(volatile u8 *)0x3D)
#define EECR    (*(volatile u8 *)0x3C)

/* Global interrupts */
/* "memory" stops the compiler moving reads/writes across sei/cli,
   otherwise a critical section can be optimised out of its cli()/sei() pair */
#define sei() __asm__ __volatile__("sei" ::: "memory")
#define cli() __asm__ __volatile__("cli" ::: "memory")


#endif /* MCU_H_ */
