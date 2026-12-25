#include <stdio.h>
#include <string.h>
#include "../utilities/STD_TYPES.h"
#include "../APP/textinput.h"
extern u32 g_simMs;
int main(void){ char b[40]=""; TextInput_t t; TI_voidInit(&t,b,30,TI_MODE_CAPS1);
 int keys[] = { 3,3, -1, 2,2, -1, 4,4,4, -1, 4,4,4, -1, 5,5,5 };
 for (unsigned i=0;i<sizeof keys/sizeof keys[0];i++){ if(keys[i]<0){g_simMs+=1200;continue;} TI_u8Key(&t,(u8)keys[i]); g_simMs+=200; printf("key %d -> '%s' mode %d pend %d\n",keys[i],b,t.mode,t.pendKey);} }
