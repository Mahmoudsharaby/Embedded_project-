#ifndef STD_TYPES_H_
#define STD_TYPES_H_

typedef unsigned char        u8;
typedef unsigned short       u16;
typedef unsigned long        u32;

typedef signed char          s8;
typedef signed short         s16;
typedef signed long          s32;

typedef float                f32;
typedef double               f64;

#define NULL_PTR             ((void *)0)

#define E_OK                 (u8)0
#define E_NOT_OK             (u8)1
#define E_TIMEOUT            (u8)2
#define E_BUSY               (u8)3

/* Boolean values */
#define TRUE                 (u8)1
#define FALSE                (u8)0

#endif /* STD_TYPES_H_ */
