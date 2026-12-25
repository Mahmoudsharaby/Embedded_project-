/******************************************************************************
 * File        : TFT_config.h
 * Layer       : HAL
 * Description : MAR2808 2.8" TFT (ILI9341, 8-bit 8080 bus) wiring on Eta32.
 *               Turn OFF on the kit DIP switches: I2C, buzzer, relay1 (PORTC),
 *               VR2/LM35, LCD, 7-seg, green & blue LEDs (PORTA).
 *****************************************************************************/
#ifndef TFT_CONFIG_H_
#define TFT_CONFIG_H_

#include "../../MCAL/DIO/DIO.h"

/* 8-bit data bus LCD_D0..LCD_D7 -> PC0..PC7 */
#define TFT_DATA_PORT PORTC_ID

/* Control lines (all on PORTA) */
#define TFT_CTRL_PORT PORTA_ID
#define TFT_CS_PIN    PIN1_ID /* LCD_CS  (also touch Y+, ADC1) */
#define TFT_RS_PIN    PIN2_ID /* LCD_RS  (also touch X-, ADC2) */
#define TFT_WR_PIN    PIN3_ID /* LCD_WR  */
#define TFT_RD_PIN    PIN4_ID /* LCD_RD  */
#define TFT_RST_PIN   PIN5_ID /* LCD_RST */

/* Memory access control. 0x48 = portrait, BGR. If the picture is mirrored,
 * try 0x88 or 0x08; if colours are swapped (red <-> blue) toggle bit 3 (0x08). */
#define TFT_MADCTL_VALUE 0x48u

/* PCB only: P-MOSFET switching the LCD shield's 5 V (gate pin LOW = on).
   0 on the Eta32 prototype: the display then only enters Sleep In and the
   backlight stays lit. */
#define TFT_PWR_ENABLED 0
#define TFT_PWR_PORT    PORTB_ID
#define TFT_PWR_PIN     PIN0_ID
#define TFT_PWR_OFF     HIGH /* P-MOSFET: gate high = LCD off */

#define TFT_WIDTH  240u
#define TFT_HEIGHT 320u

#endif /* TFT_CONFIG_H_ */
