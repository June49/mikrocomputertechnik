/*------------------------------------------------------------------------/
/  Universal string handler for user console interface
/-------------------------------------------------------------------------/
/
/  Copyright (C) 2011, ChaN, all right reserved.
/
/ * This software is a free software and there is NO WARRANTY.
/ * No restriction on use. You can use, modify and redistribute it for
/   personal, non-profit or commercial products UNDER YOUR RESPONSIBILITY.
/ * Redistributions of source code must retain the above copyright notice.
/
/-------------------------------------------------------------------------*/

/* Extensions by Peter Spindler:
 *    Use byte prefix (e.g., bd, bu)
 *    Do not use global variable for output buffer (but local variable passed by arguments)
 *    Use string length (idx and len) to protect againt memory violations
 */

#include "MicroLib/Inc/xprintf.h"

#include <stdint.h>


#if _USE_XFUNC_OUT
#include <stdarg.h>
void (*xfunc_out)(unsigned char)=0;	/* Pointer to the output stream */
//static char *outptr=0;

/*----------------------------------------------*/
/* Put a character                              */
/*----------------------------------------------*/

void xputc (char **outptr, int *idx, int len, char c)
{
    if (_CR_CRLF && c == '\n') xputc(outptr, idx, len, '\r');		/* CR -> CRLF */

    if (outptr) {
        if( idx ) {
            *idx = *idx + 1;
            if( *idx >= len ) {
                //Uart_Puts("sprintf len!\n");
                return;
            }
        }
        **outptr = (unsigned char)c;
        *outptr = *outptr + 1;
        return;
    }

    if (xfunc_out) xfunc_out((unsigned char)c);
}



/*----------------------------------------------*/
/* Put a null-terminated string                 */
/*----------------------------------------------*/

void xputs (					/* Put a string to the default device */
        char **outptr,
        int *idx,
        int len,
        const char* str				/* Pointer to the string */
)
{
    while (*str)
        xputc(outptr,idx,len,*str++);
}


void xfputs (					/* Put a string to the specified device */
        void(*func)(unsigned char),	/* Pointer to the output function */
        const char*	str				/* Pointer to the string */
)
{
    void (*pf)(unsigned char);


    pf = xfunc_out;		/* Save current output device */
    xfunc_out = func;	/* Switch output to specified device */
    while (*str)		/* Put the string */
        xputc(0,0,0,*str++);
    xfunc_out = pf;		/* Restore output device */
}



/*----------------------------------------------*/
/* Formatted string output                      */
/*----------------------------------------------*/
/*  xprintf("%d", 1234);			"1234"
    xprintf("%6d,%3d%%", -200, 5);	"  -200,  5%"
    xprintf("%-6u", 100);			"100   "
    xprintf("%ld", 12345678L);		"12345678"
    xprintf("%04x", 0xA3);			"00a3"
    xprintf("%08LX", 0x123ABC);		"00123ABC"
    xprintf("%016b", 0x550F);		"0101010100001111"
    xprintf("%s", "String");		"String"
    xprintf("%-4s", "abc");			"abc "
    xprintf("%4s", "abc");			" abc"
    xprintf("%c", 'a');				"a"
    xprintf("%f", 10.0);            <xprintf lacks floating point support>
 */

void xprintf_test( void ) {
    int8_t i8;
    int16_t i16;
    int32_t i32;
    int64_t i64;

    i8 = -1;
    xprintf("i8  (expected:                   -1): %11d, %11ld, %x, %lx\n", i8, i8, i8, i8);
    i8 = -128;
    xprintf("i8  (expected:                 -128): %11d, %11ld, %x, %lx\n", i8, i8, i8, i8);

    i16 = -1;
    xprintf("i16 (expected:                   -1): %11d, %11ld, %x, %lx\n", i16, i16, i16, i16);
    i16 = -32768;
    xprintf("i16 (expected:               -32768): %11d, %11ld, %x, %lx\n", i16, i16, i16, i16);

    i32 = -1;
    xprintf("i32 (expected:                   -1): %11d, %11ld, %x, %lx\n", i32, i32, i32, i32);
    i32 = -2147483648;
    xprintf("i32 (expected:          -2147483648): %11d, %11ld, %x, %lx\n", i32, i32, i32, i32);

    i64 = -1;
    xprintf("i64 (expected:                   -1): %20lld, %llx\n", i64, i64, i64, i64);
    i64 = -9223372036854775808;
    xprintf("i64 (expected: -9223372036854775808): %20lld, %llx\n", i64, i64, i64, i64);

    uint32_t u8;
    u8 = 1;
    xprintf("u8  (expected:                    1): %10u, %10lu, %8x, %8lx\n", u8, u8, u8, u8);
    u8 = 255;
    xprintf("u8  (expected:                  255): %10u, %10lu, %8x, %8lx\n", u8, u8, u8, u8);

    uint32_t u16;
    u16 = 1;
    xprintf("u16 (expected:                    1): %10u, %10lu, %8x, %8lx\n", u16, u16, u16, u16);
    u16 = 65535;
    xprintf("u16 (expected:                65535): %10u, %10lu, %8x, %8lx\n", u16, u16, u16, u16);


    uint32_t u32;
    u32 = 1;
    xprintf("u32 (expected:                    1): %10u, %10lu, %8x, %8lx\n", u32, u32, u32, u32);
    u32 = 4294967295;
    xprintf("u32 (expected:           4294967295): %10u, %10lu, %8x, %8lx\n", u32, u32, u32, u32);

    uint64_t u64;
    u64 = 1;
    xprintf("u64 (expected:                    1): %20llu, %16llx\n", u64, u64, u64, u64);
    u64 = 18446744073709551615;
    xprintf("u64 (expected: 18446744073709551615): %20llu, %16llx\n", u64, u64, u64, u64);

}

//#define XPRINTF_LONGLONG_ORG
#define XPRINTF_LONGLONG_PSP
static void xvnprintf (
        char **outptr,
        int *idx,
        int len,
        const char*	fmt,	/* Pointer to the format string */
        va_list arp			/* Pointer to arguments */
)
{
    unsigned int r, i, j, w, f;

#ifdef XPRINTF_LONGLONG_PSP
#define BUILD_BUG_ON(condition) ((void)sizeof(char[1 - 2*!!(condition)]))
    // in case of compiler error: treatment of 'int' in xprintf does not work if sizeof(int)>4:
    // 'int' argument is stored in uint32_t variable!
    BUILD_BUG_ON( sizeof(int) > 4 );
    uint32_t v;
    uint64_t vx;
#endif

#ifdef XPRINTF_LONGLONG_ORG
#if _USE_LONGLONG
    _LONGLONG_t v;
    unsigned _LONGLONG_t vs;
#else
    long v;
    unsigned long vs;
#endif
#endif
    char s[32], c, d, *p;

    if( outptr && idx ) {
        if( len > 0 ) {
            (*outptr)[len-1] = 0;
        } else {
            return;
        }
    }

    for (;;) {
        c = *fmt++;					/* Get a char */
        if (!c) break;				/* End of format? */
        if (c != '%') {				/* Pass through it if not a % sequense */
            xputc(outptr,idx,len,c); continue;
        }
        f = 0;
        c = *fmt++;					/* Get first char of the sequense */
        if (c == '0') {				/* Flag: '0' padded */
            f = 1; c = *fmt++;
        } else {
            if (c == '-') {			/* Flag: left justified */
                f = 2; c = *fmt++;
            }
        }
        for (w = 0; c >= '0' && c <= '9'; c = *fmt++)	/* Minimum width */
            w = w * 10 + c - '0';
        if (c == 'l' || c == 'L') { /* Prefix: Size is long */
            f |= 4; c = *fmt++;
#ifdef XPRINTF_LONGLONG_PSP
            if (c == 'l' || c == 'L') { /* Prefix: Size is long long */
                f |= 8; c = *fmt++;
            }
#endif
#ifdef XPRINTF_LONGLONG_ORG
#if _USE_LONGLONG
            if (c == 'l' || c == 'L') { /* Prefix: Size is long long */
                f |= 8; c = *fmt++;
            }
#endif
#endif
        }
        if (!c) break;				/* End of format? */
        d = c;
        if (d >= 'a') d -= 0x20;
        if( d == 'I' ) {            /* Treat %i as %d */
            d = 'D';
        }
        switch (d) {				/* Type is... */
        case 'S' :					/* String */
            p = va_arg(arp, char*);
            for (j = 0; p[j]; j++) ;
            while (!(f & 2) && j++ < w) xputc(outptr,idx,len,' ');
            xputs(outptr,idx,len,p);
            while (j++ < w) xputc(outptr,idx,len,' ');
            continue;
        case 'C' :					/* Character */
            xputc(outptr,idx,len,(char)va_arg(arp, int)); continue;
        case 'B' :					/* Binary */
            r = 2; break;
        case 'O' :					/* Octal */
            r = 8; break;
        case 'D' :					/* Signed decimal */
        case 'U' :					/* Unsigned decimal */
            r = 10; break;
        case 'X' :					/* Hexdecimal */
            r = 16; break;
        default:					/* Unknown type (passthrough) */
            xputc(outptr,idx,len,c); continue;
        }

#ifdef XPRINTF_LONGLONG_ORG
        /* Get an argument and put it in numeral */
#if _USE_LONGLONG
        /* Problem with original long long version: if argument is uint32_t and bit 31 is set, then v (int64_t) is negative (upper 32 bit are set).
         * This gives the wrong result! */
        if (f & 8) {    /* long long argument? */
            v = va_arg(arp, _LONGLONG_t);
        } else {
            if (f & 4) {    /* long argument? */
                v = (d == 'D') ? (long)va_arg(arp, long) : (long)va_arg(arp, unsigned long);
            } else {        /* int/short/char argument */
                v = (d == 'D') ? (long)va_arg(arp, int) : (long)va_arg(arp, unsigned int);
            }
        }
#else
        if (f & 4) {    /* long argument? */
            v = va_arg(arp, long);
        } else {        /* int/short/char argument */
            v = (d == 'D') ? (long)va_arg(arp, int) : (long)va_arg(arp, unsigned int);
        }
#endif
        if (d == 'D' && v < 0) {    /* Negative value? */
            v = 0 - v; f |= 16;
        }
        i = 0; vs = v; // If v is negative, then vs will also be negative. This is wrong!
        do {
            d = (char)(vs % r); vs /= r;
            if (d > 9) d += (c == 'x') ? 0x27 : 0x07;
            s[i++] = d + '0';
        } while (vs != 0 && i < sizeof s);
#endif
#ifdef XPRINTF_LONGLONG_PSP
        if( f & 8 ) { // %ll: long long
            if( d == 'D' ) { // %lld
                vx = va_arg(arp, int64_t);
                if (d == 'D' && (vx & 0x8000000000000000)) {
                    vx = 0 - vx;
                    f |= 16;
                }
            } else { // %llu, %llx
                vx = va_arg(arp, uint64_t);
            }
            i = 0;
            do {
                d = (char)(vx % r); vx /= r;
                if (d > 9) d += (c == 'x') ? 0x27 : 0x07;
                s[i++] = d + '0';
            } while (vx && i < sizeof(s));
        } else { // %l or just %
            if( d == 'D' ) {
                if( f & 4) { // %ld: long
                    v = va_arg(arp, int32_t);
                } else { // just %d
                    v = va_arg(arp, int);
                }
                if (d == 'D' && (v & 0x80000000)) {
                    v = 0 - v;
                    f |= 16;
                }
            } else {
                if( f & 4 ) { // %lu, %lx: long
                    v = va_arg(arp, uint32_t);
                } else { // just %u, %x
                    v = va_arg(arp, unsigned int);
                }
            }
            i = 0;
            do {
                d = (char)(v % r); v /= r;
                if (d > 9) d += (c == 'x') ? 0x27 : 0x07;
                s[i++] = d + '0';
            } while (v && i < sizeof(s));
        }
#endif
        if( f&1 ) { /* Flag: '0' padded, f&2 always false! */
            j = i;
            if( f & 16 ) {  /* negative? */
                xputc(outptr,idx,len,'-');
                j++;
            }
            d='0';
        } else {
            if (f & 16) s[i++] = '-'; /* negative? */
            j = i;
            d=' ';
        }

        while (!(f & 2) && j++ < w) xputc(outptr,idx,len,d);
        do xputc(outptr,idx,len,s[--i]); while(i);
        while (j++ < w) xputc(outptr,idx,len,' ');
    }

    if( outptr && idx ) {
        if( *idx < len ) {
            **outptr = 0;
        }
    }
}


void xprintf (			/* Put a formatted string to the default device */
        const char*	fmt,	/* Pointer to the format string */
        ...					/* Optional arguments */
)
{
    va_list arp;


    va_start(arp, fmt);
    xvnprintf(0, 0, 0, fmt, arp);
    va_end(arp);
}


void xsnprintf (			/* Put a formatted string to the memory */
        char* buff,			/* Pointer to the output buffer */
        int len,
        const char*	fmt,	/* Pointer to the format string */
        ...					/* Optional arguments */
)
{
    va_list arp;
    int idx=0;


    //outptr = buff;		/* Switch destination for memory */

    va_start(arp, fmt);
    xvnprintf(&buff, &idx, len, fmt, arp);
    va_end(arp);

    //*outptr = 0;		/* Terminate output string with a \0 */
    //outptr = 0;			/* Switch destination for device */
}

void xvsnprintf (			/* Put a formatted string to the memory */
        char *buff,
        int len,
        const char*	fmt,	/* Pointer to the format string */
        va_list arp  		/* Optional arguments */
)
{
    //outptr = buff;		/* Switch destination for memory */
    int idx=0;
    xvnprintf(&buff, &idx, len, fmt, arp);
    //*outptr = 0;		/* Terminate output string with a \0 */
    //outptr = 0;			/* Switch destination for device */
}


void xfprintf (					/* Put a formatted string to the specified device */
        void(*func)(unsigned char),	/* Pointer to the output function */
        const char*	fmt,			/* Pointer to the format string */
        ...							/* Optional arguments */
)
{
    va_list arp;
    void (*pf)(unsigned char);


    pf = xfunc_out;		/* Save current output device */
    xfunc_out = func;	/* Switch output to specified device */

    va_start(arp, fmt);
    xvnprintf(0,0,0,fmt, arp);
    va_end(arp);

    xfunc_out = pf;		/* Restore output device */
}



#ifdef undef
/*----------------------------------------------*/
/* Dump a line of binary dump                   */
/*----------------------------------------------*/

void put_dump (
        const void* buff,		/* Pointer to the array to be dumped */
        unsigned long addr,		/* Heading address value */
        int len,				/* Number of items to be dumped */
        int width				/* Size of the items (DF_CHAR, DF_SHORT, DF_LONG) */
)
{
    int i;
    const unsigned char *bp;
    const unsigned short *sp;
    const unsigned long *lp;


    xprintf("%08lX ", addr);		/* address */

    switch (width) {
    case DW_CHAR:
        bp = buff;
        for (i = 0; i < len; i++)		/* Hexdecimal dump */
            xprintf(" %02X", bp[i]);
        xputc(' ');
        for (i = 0; i < len; i++)		/* ASCII dump */
            xputc((bp[i] >= ' ' && bp[i] <= '~') ? bp[i] : '.');
        break;
    case DW_SHORT:
        sp = buff;
        do								/* Hexdecimal dump */
            xprintf(" %04X", *sp++);
        while (--len);
        break;
    case DW_LONG:
        lp = buff;
        do								/* Hexdecimal dump */
            xprintf(" %08LX", *lp++);
        while (--len);
        break;
    }

    xputc('\n');
}
#endif
#endif /* _USE_XFUNC_OUT */



#if _USE_XFUNC_IN
unsigned char (*xfunc_in)(void);	/* Pointer to the input stream */

/*----------------------------------------------*/
/* Get a line from the input                    */
/*----------------------------------------------*/

int xgets (		/* 0:End of stream, 1:A line arrived */
        char* buff,	/* Pointer to the buffer */
        int len		/* Buffer length */
)
{
    int c, i;


    if (!xfunc_in) return 0;		/* No input function specified */

    i = 0;
    for (;;) {
        c = xfunc_in();				/* Get a char from the incoming stream */
        if (!c) return 0;			/* End of stream? */
        if (c == '\r') break;		/* End of line? */
        if (c == '\b' && i) {		/* Back space? */
            i--;
            if (_LINE_ECHO) xputc(c);
            continue;
        }
        if (c >= ' ' && i < len - 1) {	/* Visible chars */
            buff[i++] = c;
            if (_LINE_ECHO) xputc(c);
        }
    }
    buff[i] = 0;	/* Terminate with a \0 */
    if (_LINE_ECHO) xputc('\n');
    return 1;
}


int xfgets (	/* 0:End of stream, 1:A line arrived */
        unsigned char (*func)(void),	/* Pointer to the input stream function */
        char* buff,	/* Pointer to the buffer */
        int len		/* Buffer length */
)
{
    unsigned char (*pf)(void);
    int n;


    pf = xfunc_in;			/* Save current input device */
    xfunc_in = func;		/* Switch input to specified device */
    n = xgets(buff, len);	/* Get a line */
    xfunc_in = pf;			/* Restore input device */

    return n;
}


/*----------------------------------------------*/
/* Get a value of the string                    */
/*----------------------------------------------*/
/*	"123 -5   0x3ff 0b1111 0377  w "
	    ^                           1st call returns 123 and next ptr
	       ^                        2nd call returns -5 and next ptr
                   ^                3rd call returns 1023 and next ptr
                          ^         4th call returns 15 and next ptr
                               ^    5th call returns 255 and next ptr
                                  ^ 6th call fails and returns 0
 */

int xatoi (			/* 0:Failed, 1:Successful */
        char **str,		/* Pointer to pointer to the string */
        long *res		/* Pointer to the valiable to store the value */
)
{
    unsigned long val;
    unsigned char c, r, s = 0;


    *res = 0;

    while ((c = **str) == ' ') (*str)++;	/* Skip leading spaces */

    if (c == '-') {		/* negative? */
        s = 1;
        c = *(++(*str));
    }

    if (c == '0') {
        c = *(++(*str));
        switch (c) {
        case 'x':		/* hexdecimal */
            r = 16; c = *(++(*str));
            break;
        case 'b':		/* binary */
            r = 2; c = *(++(*str));
            break;
        default:
            if (c <= ' ') return 1;	/* single zero */
            if (c < '0' || c > '9') return 0;	/* invalid char */
            r = 8;		/* octal */
        }
    } else {
        if (c < '0' || c > '9') return 0;	/* EOL or invalid char */
        r = 10;			/* decimal */
    }

    val = 0;
    while (c > ' ') {
        if (c >= 'a') c -= 0x20;
        c -= '0';
        if (c >= 17) {
            c -= 7;
            if (c <= 9) return 0;	/* invalid char */
        }
        if (c >= r) return 0;		/* invalid char for current radix */
        val = val * r + c;
        c = *(++(*str));
    }
    if (s) val = 0 - val;			/* apply sign if needed */

    *res = val;
    return 1;
}

#endif /* _USE_XFUNC_IN */
