/******************************************************************************
 * File        : storage.h
 * Layer       : APP
 * Description : Settings and phonebook kept in the ATmega32 internal EEPROM.
 *
 *   EEPROM map
 *   0x000  magic (0xA5), version
 *   0x002  speaker volume, ringer volume, mic gain
 *   0x006  touch calibration (9 bytes), 0x00F calibration-valid flag
 *   0x020  20 contacts x 32 bytes  (name[13] + number[17] + 2 spare)
 *****************************************************************************/
#ifndef STORAGE_H_
#define STORAGE_H_

#include "../utilities/STD_TYPES.h"
#include "../HAL/TOUCH/TOUCH_interface.h"

#define PB_MAX      20u
#define PB_NAME_LEN 13u /* 12 chars + '\0' */
#define PB_NUM_LEN  17u /* 16 chars + '\0' */

typedef struct
{
	char name[PB_NAME_LEN];
	char number[PB_NUM_LEN];
} Contact_t;

typedef struct
{
	u8 speakerVol; /* 0..100 */
	u8 ringerVol;  /* 0..100 */
	u8 micGain;    /* 0..15  */
} Settings_t;

extern Settings_t g_settings;

void ST_voidLoad(void); /* settings + calibration */
void ST_voidSaveSettings(void);
u8 ST_u8HasCalibration(void);
void ST_voidSaveCalibration(const TOUCH_Calib_t *cal);

u8 PB_u8Count(void);
u8 PB_u8Get(u8 ordinal, Contact_t *out); /* ordinal 0..count-1 */
u8 PB_u8Add(const char *name, const char *number);
void PB_voidDelete(u8 ordinal);
/* Looks up a number (matches the last 9 digits). TRUE + name if found. */
u8 PB_u8FindName(const char *number, char *nameOut);

#endif /* STORAGE_H_ */
