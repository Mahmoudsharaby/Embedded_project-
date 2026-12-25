#ifndef Marocs_H_
#define Marocs_H_

#define SET_BIT(REG, BIT)       ((REG) |=  (1 << (BIT)))
#define CLR_BIT(REG, BIT)       ((REG) &= ~(1 << (BIT)))
#define TOG_BIT(REG, BIT)       ((REG) ^=  (1 << (BIT)))
#define GET_BIT(REG, BIT)       (((REG) >> (BIT)) & 1)

#define SET_PORT(REG)           ((REG) = 0xFF)
#define CLR_PORT(REG)           ((REG) = 0x00)

/* Smaller / bigger of two values */
#define MIN(A, B)               (((A) < (B)) ? (A) : (B))
#define MAX(A, B)               (((A) > (B)) ? (A) : (B))

/* Logic levels */
#define HIGH                    1
#define LOW                     0

/* Logic operations */
#define OUTPUT                  1
#define INPUT                   0

#endif
