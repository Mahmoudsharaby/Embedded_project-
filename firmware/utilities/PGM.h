#ifndef PGM_H_
#define PGM_H_

/* Constant data and strings kept in flash instead of RAM (the ATmega32 has
 * only 2 KB of RAM). Same names as avr-libc's <avr/pgmspace.h>, but without
 * pulling in <avr/io.h>, whose register names clash with MCU.h. */

#include <stddef.h>
#include "STD_TYPES.h"

#if defined(__AVR__)

#define PROGMEM     __attribute__((__progmem__))

/* a string literal stored in flash: PSTR("text") */
#define PSTR(s)     (__extension__({static const char __c[] PROGMEM = (s); &__c[0];}))

/* read one byte / word / pointer from flash with the LPM instruction */
static inline u8 pgm_read_byte(const void *Copy_pvAddress)
{
	u8 local_u8Value;
	__asm__ __volatile__("lpm %0, Z" : "=r"(local_u8Value) : "z"(Copy_pvAddress));
	return local_u8Value;
}

static inline u16 pgm_read_word(const void *Copy_pvAddress)
{
	u16 local_u16Value;
	__asm__ __volatile__("lpm %A0, Z+" "\n\t" "lpm %B0, Z"
	                     : "=r"(local_u16Value), "+z"(Copy_pvAddress));
	return local_u16Value;
}

static inline const void *pgm_read_ptr(const void *Copy_pvAddress)
{
	return (const void *)pgm_read_word(Copy_pvAddress);
}

/* string functions from avr-libc whose second argument is in flash */
extern void  *memcpy_P(void *, const void *, size_t);
extern char  *strcpy_P(char *, const char *);
extern char  *strncpy_P(char *, const char *, size_t);
extern char  *strcat_P(char *, const char *);
extern int    strcmp_P(const char *, const char *);
extern int    strncmp_P(const char *, const char *, size_t);
/* avr-libc names the real function __strlen_P (strlen_P is an inline wrapper there) */
extern size_t __strlen_P(const char *);
#define strlen_P(s) __strlen_P(s)
extern char  *strstr_P(const char *, const char *);

#else
/* PC build (screen simulator in sim/): flash is ordinary memory */
#include <string.h>
#define PROGMEM
#define PSTR(s)             (s)
#define pgm_read_byte(p)    (*(const u8 *)(p))
#define pgm_read_word(p)    (*(const u16 *)(p))
#define pgm_read_ptr(p)     (*(const void * const *)(p))
#define memcpy_P            memcpy
#define strcpy_P            strcpy
#define strncpy_P           strncpy
#define strcat_P            strcat
#define strcmp_P            strcmp
#define strncmp_P           strncmp
#define strlen_P            strlen
#define strstr_P            strstr
#endif /* __AVR__ */

#endif /* PGM_H_ */
