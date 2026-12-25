/******************************************************************************
 * File        : storage.c
 * Layer       : APP
 * Description : EEPROM settings and phonebook.
 *****************************************************************************/
#include <string.h>
#include "../utilities/STD_TYPES.h"
#include "../MCAL/EEPROM/EEPROM_interface.h"
#include "../HAL/TOUCH/TOUCH_interface.h"
#include "storage.h"

#define EE_MAGIC_ADDR    0x000u
#define EE_SETTINGS_ADDR 0x002u
#define EE_CAL_ADDR      0x006u
#define EE_CAL_FLAG_ADDR 0x00Fu
#define EE_PB_ADDR       0x020u
#define EE_PB_STRIDE     32u

#define EE_MAGIC     0xA5u
#define EE_VERSION   0x01u
#define EE_CAL_VALID 0x5Au

Settings_t g_settings;

/* one byte by value (wraps the EEPROM driver's pointer-style read) */
static u8 STORAGE_u8EeRead(u16 Copy_u16Address)
{
	u8 local_u8Data = 0;
	EEPROM_u8ReadByte(Copy_u16Address, &local_u8Data);
	return local_u8Data;
}

static void ST_voidFormat(void)
{
	g_settings.speakerVol = 70;
	g_settings.ringerVol = 80;
	g_settings.micGain = 10;
	ST_voidSaveSettings();
	EEPROM_u8WriteByte(EE_CAL_FLAG_ADDR, 0x00);
	for (u8 i = 0; i < PB_MAX; i++)
	{
		EEPROM_u8WriteByte(EE_PB_ADDR + (u16)i * EE_PB_STRIDE, 0x00);
	}
	EEPROM_u8WriteByte(EE_MAGIC_ADDR, EE_MAGIC);
	EEPROM_u8WriteByte(EE_MAGIC_ADDR + 1u, EE_VERSION);
}

void ST_voidLoad(void)
{
	TOUCH_Calib_t cal;
	if ((STORAGE_u8EeRead(EE_MAGIC_ADDR) != EE_MAGIC) || (STORAGE_u8EeRead(EE_MAGIC_ADDR + 1u) != EE_VERSION))
	{
		ST_voidFormat(); /* first boot / new chip */
	}
	EEPROM_u8ReadBlock(EE_SETTINGS_ADDR, &g_settings, sizeof g_settings);
	if (ST_u8HasCalibration())
	{
		EEPROM_u8ReadBlock(EE_CAL_ADDR, &cal, sizeof cal);
		TOUCH_voidSetCalibration(&cal);
	}
}

void ST_voidSaveSettings(void)
{
	EEPROM_u8WriteBlock(EE_SETTINGS_ADDR, &g_settings, sizeof g_settings);
}

u8 ST_u8HasCalibration(void)
{
	return (STORAGE_u8EeRead(EE_CAL_FLAG_ADDR) == EE_CAL_VALID) ? TRUE : FALSE;
}

void ST_voidSaveCalibration(const TOUCH_Calib_t *cal)
{
	EEPROM_u8WriteBlock(EE_CAL_ADDR, cal, sizeof *cal);
	EEPROM_u8WriteByte(EE_CAL_FLAG_ADDR, EE_CAL_VALID);
}

/*----------------------------- phonebook ---------------------------------*/
static u8 PB_u8SlotUsed(u8 slot)
{
	u8 b = STORAGE_u8EeRead(EE_PB_ADDR + (u16)slot * EE_PB_STRIDE);
	return ((b != 0x00u) && (b != 0xFFu)) ? TRUE : FALSE;
}

/* ordinal -> physical slot, 0xFF if not found */
static u8 PB_u8Slot(u8 ordinal)
{
	for (u8 s = 0; s < PB_MAX; s++)
	{
		if (PB_u8SlotUsed(s))
		{
			if (ordinal == 0u)
			{
				return s;
			}
			ordinal--;
		}
	}
	return 0xFFu;
}

u8 PB_u8Count(void)
{
	u8 n = 0;
	for (u8 s = 0; s < PB_MAX; s++)
	{
		n += PB_u8SlotUsed(s);
	}
	return n;
}

u8 PB_u8Get(u8 ordinal, Contact_t *out)
{
	u8 s = PB_u8Slot(ordinal);
	if (s == 0xFFu)
	{
		return FALSE;
	}
	EEPROM_u8ReadBlock(EE_PB_ADDR + (u16)s * EE_PB_STRIDE, out, sizeof *out);
	out->name[PB_NAME_LEN - 1u] = '\0';
	out->number[PB_NUM_LEN - 1u] = '\0';
	return TRUE;
}

u8 PB_u8Add(const char *name, const char *number)
{
	Contact_t c;
	for (u8 s = 0; s < PB_MAX; s++)
	{
		if (!PB_u8SlotUsed(s))
		{
			memset(&c, 0, sizeof c);
			strncpy(c.name, name, PB_NAME_LEN - 1u);
			strncpy(c.number, number, PB_NUM_LEN - 1u);
			if (c.name[0] == '\0')
			{
				c.name[0] = '?';
			}
			EEPROM_u8WriteBlock(EE_PB_ADDR + (u16)s * EE_PB_STRIDE, &c, sizeof c);
			return TRUE;
		}
	}
	return FALSE; /* full */
}

void PB_voidDelete(u8 ordinal)
{
	u8 s = PB_u8Slot(ordinal);
	if (s != 0xFFu)
	{
		EEPROM_u8WriteByte(EE_PB_ADDR + (u16)s * EE_PB_STRIDE, 0x00);
	}
}

static const char *PB_pcTail(const char *n)
{
	u8 len = (u8)strlen(n);
	return (len > 9u) ? (n + len - 9u) : n;
}

u8 PB_u8FindName(const char *number, char *nameOut)
{
	Contact_t c;
	if ((number == NULL_PTR) || (number[0] == '\0'))
	{
		return FALSE;
	}
	for (u8 s = 0; s < PB_MAX; s++)
	{
		if (!PB_u8SlotUsed(s))
		{
			continue;
		}
		EEPROM_u8ReadBlock(EE_PB_ADDR + (u16)s * EE_PB_STRIDE, &c, sizeof c);
		c.number[PB_NUM_LEN - 1u] = '\0';
		if (strcmp(PB_pcTail(c.number), PB_pcTail(number)) == 0)
		{
			c.name[PB_NAME_LEN - 1u] = '\0';
			strcpy(nameOut, c.name);
			return TRUE;
		}
	}
	return FALSE;
}
