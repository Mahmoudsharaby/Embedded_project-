#include "../../utilities/STD_TYPES.h"
#include "../../utilities/Marocs.h"
#include "../../utilities/MCU.h"

#include "EEPROM_interface.h"
#include "EEPROM_private.h"

/* EEPROM Read Byte */
u8 EEPROM_u8ReadByte(u16 Copy_u16Address, u8 *Copy_pu8Data)
{
	u8 local_status = E_NOT_OK;

	if ((Copy_pu8Data != NULL_PTR) && (Copy_u16Address < EEPROM_SIZE))
	{
		/* Wait for the last write to finish */
		while (GET_BIT(EECR, EECR_EEWE) == 1);

		EEARH = (u8)(Copy_u16Address >> 8);
		EEARL = (u8)Copy_u16Address;

		/* Start the read, the data is ready at once */
		SET_BIT(EECR, EECR_EERE);
		*Copy_pu8Data = EEDR;

		local_status = E_OK;
	}

	return local_status;
}

/* EEPROM Write Byte */
u8 EEPROM_u8WriteByte(u16 Copy_u16Address, u8 Copy_u8Data)
{
	u8 local_status = E_NOT_OK;
	u8 local_u8Old = 0;
	u8 local_u8Sreg = 0;

	if (EEPROM_u8ReadByte(Copy_u16Address, &local_u8Old) == E_OK)
	{
		/* Same value already there: skip the write to save EEPROM wear */
		if (local_u8Old != Copy_u8Data)
		{
			while (GET_BIT(EECR, EECR_EEWE) == 1);

			EEARH = (u8)(Copy_u16Address >> 8);
			EEARL = (u8)Copy_u16Address;
			EEDR = Copy_u8Data;

			/* Timed sequence: EEWE must follow EEMWE within 4 cycles,
			   so no interrupt may run in between */
			local_u8Sreg = SREG;
			cli();
			EECR = (1 << EECR_EEMWE);
			EECR = (1 << EECR_EEMWE) | (1 << EECR_EEWE);
			SREG = local_u8Sreg;
		}

		local_status = E_OK;
	}

	return local_status;
}

/* EEPROM Read Block */
u8 EEPROM_u8ReadBlock(u16 Copy_u16Address, void *Copy_pvData, u16 Copy_u16Length)
{
	u8 local_status = E_NOT_OK;
	u8 *local_pu8Data = (u8 *)Copy_pvData;
	u16 local_u16Index = 0;

	if ((Copy_pvData != NULL_PTR) && (((u32)Copy_u16Address + Copy_u16Length) <= EEPROM_SIZE))
	{
		for (local_u16Index = 0; local_u16Index < Copy_u16Length; local_u16Index++)
		{
			EEPROM_u8ReadByte(Copy_u16Address + local_u16Index, &local_pu8Data[local_u16Index]);
		}

		local_status = E_OK;
	}

	return local_status;
}

/* EEPROM Write Block */
u8 EEPROM_u8WriteBlock(u16 Copy_u16Address, const void *Copy_pvData, u16 Copy_u16Length)
{
	u8 local_status = E_NOT_OK;
	const u8 *local_pu8Data = (const u8 *)Copy_pvData;
	u16 local_u16Index = 0;

	if ((Copy_pvData != NULL_PTR) && (((u32)Copy_u16Address + Copy_u16Length) <= EEPROM_SIZE))
	{
		for (local_u16Index = 0; local_u16Index < Copy_u16Length; local_u16Index++)
		{
			EEPROM_u8WriteByte(Copy_u16Address + local_u16Index, local_pu8Data[local_u16Index]);
		}

		local_status = E_OK;
	}

	return local_status;
}
