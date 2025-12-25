#ifndef __utils_h__
#define __utils_h__

#include <reg52.h>

#ifndef FOSC
    #define FOSC 11059200L  
#endif

#define TICKS_PER_MS  (FOSC / 12000)

#define CALC_RELOAD_16BIT(ms) (65536 - ((unsigned long)(ms) * TICKS_PER_MS))

#define CALC_RELOAD_8BIT(counts) (256 - (counts))

#define uint unsigned int
#define uchar unsigned char

uchar code number_code[] = { 0xc0, 0xf9, 0xa4, 0xb0, 0x99, 0x92, 0x82, 0xf8, 0x80, 0x90, 0xff };
uchar code char_code[] = { 0x88, 0x83, 0xc6, 0xa1, 0xff };  // A ~ D
uchar empty = 0xff;

#endif