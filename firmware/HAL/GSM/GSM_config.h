/******************************************************************************
 * File        : GSM_config.h
 * Layer       : HAL
 * Description : SIM800L (red mini board) wiring and timing on the Eta32.
 *               Turn OFF on the kit DIP switches: USB/CH340, RS232, RS485,
 *               IR receiver.
 *
 *   SIM800L TXD  -> 1N4148 (cathode at SIM) -> PD0 (RXD), 10k PD0->5V
 *                   (2.8 V -> 5 V; a 74HCT125 also works, NOT a 74HC125)
 *   SIM800L RXD  <- 10k/15k divider <- PD1 (TXD) 5 V -> 3.0 V
 *   SIM800L RING -> 1N4148 (cathode at SIM) -> PD2 (INT0), 10k PD2->5V
 *   SIM800L RST  <- 2N2222 (NPN) collector; base <- 10k <- PD4 (PD4 HIGH = reset)
 *   SIM800L VCC  <- 18650 cell (3.7-4.2 V) + 2200 uF, GND common with kit
 *****************************************************************************/
#ifndef GSM_CONFIG_H_
#define GSM_CONFIG_H_

#include "../../MCAL/DIO/DIO.h"

#define GSM_RST_PORT   PORTD_ID
#define GSM_RST_PIN    PIN4_ID
#define GSM_RST_ACTIVE HIGH /* through NPN transistor */

#define GSM_USE_RI_INT 1 /* RING pin on INT0 */

/* Modem sleep (AT+CSCLK=1): the SIM800L sleeps (~1 mA instead of ~10 mA)
   while its DTR pin is HIGH. Needs a wire MCU pin -> 10k -> DTR, 15k DTR -> GND
   (DTR is a 2.8 V input). Leave 0 until DTR is wired: with CSCLK=1 and DTR
   floating the modem may sleep and stop answering. */
#define GSM_USE_DTR_SLEEP 0
#define GSM_DTR_PORT      PORTB_ID
#define GSM_DTR_PIN       PIN1_ID

#define GSM_LINE_MAX      170u /* longest line kept from the modem (UCS2 headers are long) */
#define GSM_EVT_QUEUE_LEN 4u

#define GSM_TIMEOUT_SHORT 1000u  /* ms, ordinary AT commands */
#define GSM_TIMEOUT_SMS   20000u /* ms, AT+CMGS */
#define GSM_TIMEOUT_LIST  8000u  /* ms, AT+CMGL */
#define GSM_BOOT_DELAY    3000u  /* ms after reset */

#endif /* GSM_CONFIG_H_ */
