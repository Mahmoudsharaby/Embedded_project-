#ifndef MCAL_EEPROM_EEPROM_INTERFACE_H_
#define MCAL_EEPROM_EEPROM_INTERFACE_H_

#include "../../utilities/STD_TYPES.h"

/* Internal EEPROM of the ATmega32 (contacts, settings, touch calibration).
   Not the external 24C02 of HAL/EEPROM. */
#define EEPROM_SIZE     1024

/* Internal EEPROM APIs */
u8 EEPROM_u8ReadByte(u16 Copy_u16Address, u8 *Copy_pu8Data);
u8 EEPROM_u8WriteByte(u16 Copy_u16Address, u8 Copy_u8Data);      /* skips the write if unchanged */
u8 EEPROM_u8ReadBlock(u16 Copy_u16Address, void *Copy_pvData, u16 Copy_u16Length);
u8 EEPROM_u8WriteBlock(u16 Copy_u16Address, const void *Copy_pvData, u16 Copy_u16Length);

#endif /* MCAL_EEPROM_EEPROM_INTERFACE_H_ */
