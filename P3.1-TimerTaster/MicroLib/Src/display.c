#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdarg.h>
#include "driverlib/inc/hw_types.h"
#include "driverlib/inc/hw_memmap.h"
#include "driverlib/pin.h"
#include "driverlib/gpio.h"
#include "microlib/inc/pin.h"
#include "microlib/inc/spi.h"
#include "microlib/inc/uart.h"
#include "microlib/inc/font.h"
#include "microlib/inc/display.h"

#define SPICLK        25000000
#define DISPLAY_X          102
#define DISPLAY_Y           64
#define DISPLAY_FONT_WIDTH  6

//#define DISPLAY_LIMIT(x,max) {if(x>max) x=max; }
#define SWAP(type, i, j) {type t = i; i = j; j = t;}

#define DISPLAY_USE_FRAMEBUFFER

#ifdef DISPLAY_USE_FRAMEBUFFER
static uint8_t Display_FrameBuffer[DISPLAY_X*DISPLAY_Y/8] = {0};
static uint8_t *Display_FrameBufferPtr;
static uint8_t *Display_FrameBufferPtrEnd;
//static uint8_t Display_UseFrameBuffer = 0;
#endif

#define DISPLAY_PIN_DC   13
#define DISPLAY_PIN_CS   8



static void Display_InitLowLevel( void )
{
    //Pin_Config(DISPLAY_PIN_DC,GPIO_DIR_MODE_OUT,PIN_TYPE_STD); // Display DC
    Pin_Init(DISPLAY_PIN_DC,PIN_GPIO_OUT); // Display DC
    Pin_Init(DISPLAY_PIN_CS,PIN_GPIO_OUT); // Display CS
    Spi_InitExt(SPI_0,1000000,8,0,0);
}

static void Display_Write( const uint8_t data )
{
    Pin_SetOutputLow(DISPLAY_PIN_CS);
    Spi_TransferExt(SPI_0,(void*)&data,NULL,1);
    Pin_SetOutputHigh(DISPLAY_PIN_CS);
}

/*
static void Display_WriteData( const uint8_t data)
{
    //GPIO_write(GPIO_DISP_DC,1);
    Pin_SetOutputHigh(DISPLAY_PIN_DC);
    Display_Write( data );
}
*/

static void Display_WriteCommand( const uint8_t data)
{
    //GPIO_write(GPIO_DISP_DC,0);
    Pin_SetOutputLow(DISPLAY_PIN_DC);
    Display_Write( data );
}

void Display_SetCursor( uint8_t Row, uint8_t Col )
{
#ifdef DISPLAY_USE_FRAMEBUFFER
    Display_FrameBufferPtr = &Display_FrameBuffer[Col*DISPLAY_FONT_WIDTH+Row*DISPLAY_X];
    if( Display_FrameBufferPtr >= Display_FrameBufferPtrEnd ) {
        Display_FrameBufferPtr = Display_FrameBufferPtrEnd;
    }
#else
    uint8_t x;
    x = Col*DISPLAY_FONT_WIDTH;
    Display_WriteCommand(0x00|(x&0x0f));
    Display_WriteCommand(0x10|((x>>4)&0x0f));
    Display_WriteCommand(0xB0|Row);
#endif
}


void Display_Clear(void)
{
#ifdef DISPLAY_USE_FRAMEBUFFER
    uint16_t i;
    for( i = 0; i < (DISPLAY_X * DISPLAY_Y / 8); i++ ) {
        Display_FrameBuffer[i]=0;
    }
#else
    uint8_t x, y;
    for( y=0; y < DISPLAY_Y/8; y++) {
        Display_SetCursor(y,0);
        for( x = 0; x < DISPLAY_X; x++ ) {
            Display_WriteData(0);
        }
    }
#endif
}



void Display_SetPixel( int16_t x, int16_t y, uint16_t color )
{
#ifdef DISPLAY_USE_FRAMEBUFFER
    if( (x >= 0) && (y >= 0) && (x < DISPLAY_X) && (y < DISPLAY_Y) ) {
        if( color == 0 ) {
            Display_FrameBuffer[x+(y/8)*DISPLAY_X] &= ~(1<<(y%8));
        } else {
            Display_FrameBuffer[x+(y/8)*DISPLAY_X] |= (1<<(y%8));
        }
    }
#endif
}

void Display_Update( void )
{
#ifdef DISPLAY_USE_FRAMEBUFFER
    uint16_t y;

    for( y = 0; y < DISPLAY_Y/8; y++ ) {
        Display_WriteCommand(0x00);
        Display_WriteCommand(0x10);
        Display_WriteCommand(0xB0|y);

        Pin_SetOutputHigh(DISPLAY_PIN_DC);
        Pin_SetOutputLow(DISPLAY_PIN_CS);
        Spi_TransferExt(SPI_0,(void*)&Display_FrameBuffer[y*DISPLAY_X],NULL,DISPLAY_X);
        Pin_SetOutputHigh(DISPLAY_PIN_CS);
    }

#endif
}

/*
void Display_DrawRect( const uint8_t x0, const uint8_t y0, const uint8_t x1, const uint8_t y1, const uint8_t color )
{
    uint8_t x,y;
    uint8_t x0_, y0_, x1_, y1_;

    if( x0 <= x1 ) {
        x0_ = x0;
        x1_ = x1;
    } else {
        x0_ = x1;
        x1_ = x0;
    }

    if( y0 <= y1 ) {
        y0_ = y0;
        y1_ = y1;
    } else {
        y0_ = y1;
        y1_ = y0;
    }

    DISPLAY_LIMIT(x0_,DISPLAY_X-1);
    DISPLAY_LIMIT(x1_,DISPLAY_X-1);
    DISPLAY_LIMIT(y0_,DISPLAY_Y-1);
    DISPLAY_LIMIT(y1_,DISPLAY_Y-1);
    for(x=x0_;x<=x1_;x++) {
        for(y=y0_;y<=y1_;y++) {
            if( color==1 ) {
                Display_SetPixel(x,y);
            } else {
                Display_ClearPixel(x,y);
            }
        }
    }
}
 */

static void Display_DrawHLine( int16_t x, int16_t y, int16_t l, uint16_t Color)
{
    uint16_t i;
    if (l<0) {
        l = -l;
        x -= l;
    }
    for (i=0; i<l+1; i++) {
        Display_SetPixel(x+i,y,Color);
    }
}

static void Display_DrawVLine(int16_t x, int16_t y, int16_t l, uint16_t Color)
{
    uint16_t i;
    if (l<0) {
        l = -l;
        y -= l;
    }
    for (i=0; i<l+1; i++) {
        Display_SetPixel(x,y+i,Color);
    }
}

void Display_DrawLine(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t Color)
{
    if (y1==y2)
        Display_DrawHLine(x1, y1, x2-x1, Color);
    else if (x1==x2)
        Display_DrawVLine(x1, y1, y2-y1, Color);
    else
    {

        uint16_t dx = (x2 > x1 ? x2 - x1 : x1 - x2);
        int16_t  xstep =  x2 > x1 ? 1 : -1;
        uint16_t dy = (y2 > y1 ? y2 - y1 : y1 - y2);
        int16_t  ystep =  y2 > y1 ? 1 : -1;
        int16_t  x = x1, y = y1;

        if (dx < dy) {
            int t = - (dy >> 1);
            while (1) {
                Display_SetPixel(x,y,Color);
                if (y == y2)
                    return;
                y += ystep;
                t += dx;
                if (t >= 0) {
                    x += xstep;
                    t   -= dy;
                }
            }
        } else {
            int t = - (dx >> 1);
            while (1) {
                Display_SetPixel(x,y,Color);
                if (x == x2)
                    return;
                x += xstep;
                t += dy;
                if (t >= 0) {
                    y += ystep;
                    t   -= dx;
                }
            }
        }
    }
}

#define MIN(a,b) (a<b?a:b)
#define MAX(a,b) (a>b?a:b)

#ifdef undef
void Display_DrawLineThick(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t Thick, uint16_t Color)
{
    int16_t tDeltaX;
    int16_t tDeltaY;
    int16_t tDeltaXTimes2;
    int16_t tDeltaYTimes2;
    int16_t tError;
    int16_t tStepX;
    int16_t tStepY;
    int16_t x,y;
    if ((x1 == x2) || (y1 == y2)) {
        //horizontal or vertical line -> directly add all points
        int16_t sx = MIN(x1, x2);
        int16_t sy = MIN(y1, y2);
        int16_t ex = MAX(x1, x2);
        int16_t ey = MAX(y1, y2);
        for (y = sy; y <= ey; y++) {
            for (x = sx; x <= ex; x++) {
                //visitor.visit(x, y);
                Display_SetPixel(x,y,Color);
            }
        }
    } else {
        //calculate direction
        tDeltaX = x2 - x1;
        tDeltaY = y2 - y1;
        if (tDeltaX < 0) {
            tDeltaX = -tDeltaX;
            tStepX = -1;
        } else {
            tStepX = +1;
        }
        if (tDeltaY < 0) {
            tDeltaY = -tDeltaY;
            tStepY = -1;
        } else {
            tStepY = +1;
        }
        tDeltaXTimes2 = tDeltaX << 1;
        tDeltaYTimes2 = tDeltaY << 1;
        // add start pixel
        //visitor.visit(aXStart, aYStart);
        x = x1;
        y = y1;
        Display_SetPixel(x, y,Color);
        if (tDeltaX > tDeltaY) {
            // start value represents a half step in Y direction
            tError = tDeltaYTimes2 - tDeltaX;
            while (x != x2) {
                // step in main direction
                x += tStepX;
                if (tError >= 0) {
                    /*
                    if (overlap.contains(Overlap.MAJOR)) {
                        // draw pixel in main direction before changing
                        visitor.visit(aXStart, aYStart);
                    }
                     */
                    // change Y
                    y += tStepY;
                    /*
                    if (overlap.contains(Overlap.MINOR)) {
                        // draw pixel in minor direction before changing
                        visitor.visit(aXStart - tStepX, aYStart);
                    }
                     */
                    tError -= tDeltaXTimes2;
                }
                tError += tDeltaYTimes2;
                //visitor.visit(aXStart, aYStart);
                Display_SetPixel(x, y,Color);
            }
        } else {
            tError = tDeltaXTimes2 - tDeltaY;
            while (y != y2) {
                y += tStepY;
                if (tError >= 0) {
                    /*
                    if (overlap.contains(Overlap.MAJOR)) {
                        // draw pixel in main direction before changing
                        visitor.visit(aXStart, aYStart);
                    }
                     */
                    x += tStepX;
                    /*
                    if (overlap.contains(Overlap.MINOR)) {
                        // draw pixel in minor direction before changing
                        visitor.visit(aXStart, aYStart - tStepY);
                    }
                     */
                    tError -= tDeltaYTimes2;
                }
                tError += tDeltaXTimes2;
                //visitor.visit(aXStart, aYStart);
                Display_SetPixel(x, y,Color);
            }
        }
    }
}
#endif

typedef enum {
    OVERLAP_NONE=0,
    OVERLAP_MAJOR=1,
    OVERLAP_MINOR=2
} OVERLAP_MODE_TypeDef;

static void Display_DrawLineThickOverlap(int16_t aXStart, int16_t aYStart, int16_t aXEnd, int16_t aYEnd, uint16_t Color, uint8_t overlap) {
    int16_t tDeltaX;
    int16_t tDeltaY;
    int16_t tDeltaXTimes2;
    int16_t tDeltaYTimes2;
    int16_t tError;
    int16_t tStepX;
    int16_t tStepY;
    int16_t x,y;

    if ((aXStart == aXEnd) || (aYStart == aYEnd)) {
        //horizontal or vertical line -> directly add all points
        int16_t sx = MIN(aXStart, aXEnd);
        int16_t sy = MIN(aYStart, aYEnd);
        int16_t ex = MAX(aXStart, aXEnd);
        int16_t ey = MAX(aYStart, aYEnd);

        for ( y = sy; y <= ey; y++) {
            for ( x = sx; x <= ex; x++) {
                //visitor.visit(x, y);
                Display_SetPixel(x,y,Color);
            }
        }
    } else {
        //calculate direction
        tDeltaX = aXEnd - aXStart;
        tDeltaY = aYEnd - aYStart;
        if (tDeltaX < 0) {
            tDeltaX = -tDeltaX;
            tStepX = -1;
        } else {
            tStepX = +1;
        }
        if (tDeltaY < 0) {
            tDeltaY = -tDeltaY;
            tStepY = -1;
        } else {
            tStepY = +1;
        }
        tDeltaXTimes2 = tDeltaX << 1;
        tDeltaYTimes2 = tDeltaY << 1;
        // add start pixel
        Display_SetPixel(aXStart, aYStart,1);
        if (tDeltaX > tDeltaY) {
            tError = tDeltaYTimes2 - tDeltaX;
            while (aXStart != aXEnd) {
                aXStart += tStepX;
                if (tError >= 0) {
                    if (overlap & OVERLAP_MAJOR ) { // draw pixel in main direction before changing
                        Display_SetPixel(aXStart, aYStart, Color );
                    }
                    aYStart += tStepY;
                    if (overlap & OVERLAP_MINOR ) { // draw pixel in minor direction before changing
                        Display_SetPixel(aXStart - tStepX, aYStart, Color);
                    }
                    tError -= tDeltaXTimes2;
                }
                tError += tDeltaYTimes2;
                Display_SetPixel(aXStart, aYStart, Color);
            }
        } else {
            tError = tDeltaXTimes2 - tDeltaY;
            while (aYStart != aYEnd) {
                aYStart += tStepY;
                if (tError >= 0) {
                    if (overlap & OVERLAP_MAJOR ) { // draw pixel in main direction before changing
                        Display_SetPixel(aXStart, aYStart, Color);
                    }
                    aXStart += tStepX;
                    if (overlap & OVERLAP_MINOR ) { // draw pixel in minor direction before changing
                        Display_SetPixel(aXStart, aYStart - tStepY, Color);
                    }
                    tError -= tDeltaYTimes2;
                }
                tError += tDeltaXTimes2;
                Display_SetPixel(aXStart, aYStart, Color);
            }
        }
    }
}

/*
typedef enum {
    THICKNESS_COUNTERCLOCKWISE,
    THICKNESS_CLOCKWISE,
    THICKNESS_MIDDLE
} THICKNESS_MODE_TypeDef;
 */

void Display_DrawLineThick( int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t thickness, uint16_t Color ) {

    if (thickness <= 1) {
        Display_DrawLineThickOverlap(x1, y1, x2, y2, Color, OVERLAP_NONE);
    }

    int16_t tDeltaX;
    int16_t tDeltaY;
    int16_t tDeltaXTimes2;
    int16_t tDeltaYTimes2;
    int16_t tError;
    int16_t tStepX;
    int16_t tStepY;

    int16_t aXStart = x1;
    int16_t aYStart = y1;
    int16_t aXEnd = x2;
    int16_t aYEnd = y2;
    int16_t dx,dy;
    int32_t l, ThickSquare;
    int16_t i;


    ThickSquare = thickness*thickness;
    //PRINTF("Line: %d,%d-%d,%d: %d\n", x0, y0, x1, y1, thickness );

    /**
     * For coordinate system with 0.0 located at top-left.
     * Swap X and Y delta and calculate clockwise (new delta X inverted)
     * or counterclockwise (new delta Y inverted) rectangular direction.
     * The right rectangular direction for MAJOR toggles with each octant
     */
    tDeltaY = aXEnd - aXStart;
    tDeltaX = aYEnd - aYStart;
    // mirror 4 quadrants to one and adjust deltas and stepping direction
    tBoolean tSwap = true; // count effective mirroring
    if (tDeltaX < 0) {
        tDeltaX = -tDeltaX;
        tStepX = -1;
        tSwap = !tSwap;
    } else {
        tStepX = +1;
    }
    if (tDeltaY < 0) {
        tDeltaY = -tDeltaY;
        tStepY = -1;
        tSwap = !tSwap;
    } else {
        tStepY = +1;
    }
    tDeltaXTimes2 = tDeltaX << 1;
    tDeltaYTimes2 = tDeltaY << 1;
    uint8_t tOverlap;

    // adjust for right direction of thickness from line origin
    int tDrawStartAdjustCount;

    /*
    switch (mode) {
    case THICKNESS_COUNTERCLOCKWISE:
        tDrawStartAdjustCount = thickness - 1;
        break;
    case THICKNESS_CLOCKWISE:
        tDrawStartAdjustCount = 0;
        break;
    case THICKNESS_MIDDLE:
        tDrawStartAdjustCount = thickness / 2;
        break;
    default:
        break;
    }
     */

    tDrawStartAdjustCount = thickness / 2;

    // which octant are we now
    if (tDeltaX >= tDeltaY) {
        if (tSwap) {
            tDrawStartAdjustCount = (thickness - 1) - tDrawStartAdjustCount;
            tStepY = -tStepY;
        } else {
            tStepX = -tStepX;
        }
        /*
         * Vector for draw direction of lines is rectangular and counterclockwise to original line
         * Therefore no pixel will be missed if LINE_OVERLAP_MAJOR is used
         * on changing in minor rectangular direction
         */
        // adjust draw start point
        tError = tDeltaYTimes2 - tDeltaX;

        dx=0, dy=0;
        for (i = tDrawStartAdjustCount; i > 0; i--) {
            // change X (main direction here)
            dx -= tStepX;
            if (tError >= 0) {
                dy -= tStepY;
            }
            l = (dx*dx+dy*dy)*4;
            if( l > ThickSquare ) {
                break;
            }
            aXStart -= tStepX;
            aXEnd -= tStepX;
            if (tError >= 0) {
                // change Y
                aYStart -= tStepY;
                aYEnd -= tStepY;
                tError -= tDeltaXTimes2;
            }
            tError += tDeltaYTimes2;
        }
        //iterate start line
        dx=0, dy=0;
        //PRINTF("  Start 1: %d,%d-%d,%d\n", aXStart, aYStart, aXEnd, aYEnd );
        Display_DrawLineThickOverlap(aXStart, aYStart, aXEnd, aYEnd, Color, OVERLAP_NONE);
        // draw aThickness lines
        tError = tDeltaYTimes2 - tDeltaX;
        for (i = thickness; i > 1; i--) {
            // change X (main direction here)
            aXStart += tStepX;
            aXEnd += tStepX;
            dx += tStepX;
            tOverlap = OVERLAP_NONE;
            if (tError >= 0) {
                // change Y
                aYStart += tStepY;
                aYEnd += tStepY;
                dy += tStepY;
                tError -= tDeltaXTimes2;
                tOverlap = OVERLAP_MAJOR;
            }
            tError += tDeltaYTimes2;
            l = dx*dx+dy*dy;
            if( l > ThickSquare ) {
                break;
            }
            //PRINTF("  Iterate 1: %d,%d-%d,%d\n", aXStart, aYStart, aXEnd, aYEnd );
            Display_DrawLineThickOverlap(aXStart, aYStart, aXEnd, aYEnd, Color, tOverlap);
        }
    } else {
        // the other octant
        if (tSwap) {
            tStepX = -tStepX;
        } else {
            tDrawStartAdjustCount = (thickness - 1) - tDrawStartAdjustCount;
            tStepY = -tStepY;
        }
        // adjust draw start point
        tError = tDeltaXTimes2 - tDeltaY;
        dx=0, dy=0;
        for (i = tDrawStartAdjustCount; i > 0; i--) {
            dy -= tStepY;
            if (tError >= 0) {
                dx -= tStepX;
            }
            l = (dx*dx+dy*dy)*4;
            if( l > ThickSquare ) {
                break;
            }
            aYStart -= tStepY;
            aYEnd -= tStepY;
            if (tError >= 0) {
                aXStart -= tStepX;
                aXEnd -= tStepX;
                tError -= tDeltaYTimes2;
            }
            tError += tDeltaXTimes2;
        }
        //iteratestart line
        //PRINTF("  Start 2: %d,%d-%d,%d\n", aXStart, aYStart, aXEnd, aYEnd );
        Display_DrawLineThickOverlap(aXStart, aYStart, aXEnd, aYEnd, Color, OVERLAP_NONE);
        tError = tDeltaXTimes2 - tDeltaY;
        dx=0, dy=0;
        for (i = thickness; i > 1; i--) {
            aYStart += tStepY;
            aYEnd += tStepY;
            dy += tStepY;
            tOverlap = OVERLAP_NONE;
            if (tError >= 0) {
                aXStart += tStepX;
                aXEnd += tStepX;
                tError -= tDeltaYTimes2;
                dx += tStepX;
                tOverlap = OVERLAP_MAJOR;
            }
            tError += tDeltaXTimes2;
            l = dx*dx+dy*dy;
            if( l > ThickSquare ) {
                break;
            }
            //PRINTF("  Iterate 2: %d,%d-%d,%d\n", aXStart, aYStart, aXEnd, aYEnd  );
            Display_DrawLineThickOverlap(aXStart, aYStart, aXEnd, aYEnd, Color, tOverlap);
        }
    }
}

/**
 * Bresenham with thickness, but no clipping, some pixel are drawn twice (use LINE_OVERLAP_BOTH)
 * and direction of thickness changes for each octant (except for LINE_THICKNESS_MIDDLE and aThickness odd)
 */
#ifdef undef
void Display_DrawLineThickSimple(int x0, int y0, int x1, int y1, int thickness, uint16_t Color, THICKNESS_MODE_TypeDef mode) {

    int tDeltaX;
    int tDeltaY;
    int tDeltaXTimes2;
    int tDeltaYTimes2;
    int tError;
    int tStepX;
    int tStepY;

    int aXStart = x0;
    int aYStart = y0;
    int aXEnd = x1;
    int aYEnd = y1;

    int i;

    tDeltaY = aXStart - aXEnd;
    tDeltaX = aYEnd - aYStart;
    // mirror 4 quadrants to one and adjust deltas and stepping direction
    if (tDeltaX < 0) {
        tDeltaX = -tDeltaX;
        tStepX = -1;
    } else {
        tStepX = +1;
    }
    if (tDeltaY < 0) {
        tDeltaY = -tDeltaY;
        tStepY = -1;
    } else {
        tStepY = +1;
    }
    tDeltaXTimes2 = tDeltaX << 1;
    tDeltaYTimes2 = tDeltaY << 1;
    //Set<Overlap> tOverlap;
    //OVERLAP_MODE_TypeDef tOverlap;
    uint8_t tOverlap;

    // which octant are we now
    if (tDeltaX > tDeltaY) {
        if (mode == THICKNESS_MIDDLE) {
            // adjust draw start point
            tError = tDeltaYTimes2 - tDeltaX;
            for (i = thickness / 2; i > 0; i--) {
                // change X (main direction here)
                aXStart -= tStepX;
                aXEnd -= tStepX;
                if (tError >= 0) {
                    // change Y
                    aYStart -= tStepY;
                    aYEnd -= tStepY;
                    tError -= tDeltaXTimes2;
                }
                tError += tDeltaYTimes2;
            }
        }
        //draw start line
        Display_DrawLineOverlap(aXStart, aYStart, aXEnd, aYEnd, Color, OVERLAP_NONE );
        // draw aThickness lines
        tError = tDeltaYTimes2 - tDeltaX;
        for (i = thickness; i > 1; i--) {
            // change X (main direction here)
            aXStart += tStepX;
            aXEnd += tStepX;
            tOverlap = OVERLAP_NONE;
            if (tError >= 0) {
                // change Y
                aYStart += tStepY;
                aYEnd += tStepY;
                tError -= tDeltaXTimes2;
                //tOverlap = EnumSet.of(Overlap.MINOR, Overlap.MAJOR);
                tOverlap = OVERLAP_MINOR | OVERLAP_MAJOR;
            }
            tError += tDeltaYTimes2;
            Display_DrawLineOverlap(aXStart, aYStart, aXEnd, aYEnd, Color, tOverlap);
        }
    } else {
        // adjust draw start point
        if (mode == THICKNESS_MIDDLE) {
            tError = tDeltaXTimes2 - tDeltaY;
            for (i = thickness / 2; i > 0; i--) {
                aYStart -= tStepY;
                aYEnd -= tStepY;
                if (tError >= 0) {
                    aXStart -= tStepX;
                    aXEnd -= tStepX;
                    tError -= tDeltaYTimes2;
                }
                tError += tDeltaXTimes2;
            }
        }
        //draw start line
        Display_DrawLineOverlap(aXStart, aYStart, aXEnd, aYEnd, Color, OVERLAP_NONE);
        tError = tDeltaXTimes2 - tDeltaY;
        for (i = thickness; i > 1; i--) {
            aYStart += tStepY;
            aYEnd += tStepY;
            tOverlap = OVERLAP_NONE;
            if (tError >= 0) {
                aXStart += tStepX;
                aXEnd += tStepX;
                tError -= tDeltaYTimes2;
                //tOverlap = EnumSet.of(Overlap.MINOR, Overlap.MAJOR);
                tOverlap = OVERLAP_MINOR | OVERLAP_MAJOR;
            }
            tError += tDeltaXTimes2;
            Display_DrawLineOverlap(aXStart, aYStart, aXEnd, aYEnd, Color, tOverlap);
        }
    }
}
#endif


void Display_DrawRect(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t Color)
{
    if (x1>x2) {
        SWAP(int16_t, x1, x2);
    }
    if (y1>y2) {
        SWAP(int16_t, y1, y2);
    }

    Display_DrawHLine(x1, y1, x2-x1, Color);
    Display_DrawHLine(x1, y2, x2-x1, Color);
    Display_DrawVLine(x1, y1, y2-y1, Color);
    Display_DrawVLine(x2, y1, y2-y1, Color);
}

void Display_FillRect(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t Color)
{
    int16_t i;
    if (x1>x2) {
        SWAP(int16_t, x1, x2);
    }
    if (y1>y2) {
        SWAP(int16_t, y1, y2);
    }
    for (i=0; i<((x2-x1)/2)+1; i++) {
        Display_DrawVLine(x1+i, y1, y2-y1, Color);
        Display_DrawVLine(x2-i, y1, y2-y1, Color);
    }

}

void Display_DrawCircle(int16_t x, int16_t y, int16_t Radius, uint16_t Color)
{
    int16_t f = 1 - Radius;
    int16_t ddF_x = 1;
    int16_t ddF_y = -2 * Radius;
    int16_t x1 = 0;
    int16_t y1 = Radius;

    Display_SetPixel(x, y + Radius,Color);
    Display_SetPixel(x, y - Radius,Color);
    Display_SetPixel(x + Radius, y,Color);
    Display_SetPixel(x - Radius, y,Color);


    while(x1 < y1) {
        if(f >= 0) {
            y1--;
            ddF_y += 2;
            f += ddF_y;
        }
        x1++;
        ddF_x += 2;
        f += ddF_x;
        Display_SetPixel(x + x1, y + y1,Color);
        Display_SetPixel(x - x1, y + y1,Color);
        Display_SetPixel(x + x1, y - y1,Color);
        Display_SetPixel(x - x1, y - y1,Color);
        Display_SetPixel(x + y1, y + x1,Color);
        Display_SetPixel(x - y1, y + x1,Color);
        Display_SetPixel(x + y1, y - x1,Color);
        Display_SetPixel(x - y1, y - x1,Color);
    }

}


void Display_FillCircle( int16_t x, int16_t y, int16_t Radius, uint16_t Color)
{
    int16_t x1,y1;

    for( y1=-Radius; y1<=0; y1++) {
        for( x1=-Radius; x1<=0; x1++) {
            if(x1*x1+y1*y1 <= Radius*Radius) {
                Display_DrawHLine(x+x1, y+y1, 2*(-x1), Color);
                Display_DrawHLine(x+x1, y-y1, 2*(-x1), Color);
                break;
            }
        }
    }
}


//This function takes in a character, looks it up in the font table/array
//And writes it to the screen
//Each character is 8 bits tall and 5 bits wide. We pad one blank column of
//pixels on each side of the character for readability.
void Display_PutChar( const char character)
{
    uint8_t i;
#ifdef DISPLAY_USE_FRAMEBUFFER
        for( i = 0; i < DISPLAY_FONT_WIDTH-1; i ++) {
            *Display_FrameBufferPtr = CGROM[character - 32][i];
            if( Display_FrameBufferPtr < Display_FrameBufferPtrEnd ) {
                Display_FrameBufferPtr++;
            }
        }
        *Display_FrameBufferPtr = 0;
        if( Display_FrameBufferPtr < Display_FrameBufferPtrEnd ) {
            Display_FrameBufferPtr++;
        }
#else
        for( i = 0; i < DISPLAY_FONT_WIDTH-1; i ++) {
            Display_WriteData(CGROM[character - 0x20][i]);
        }
        Display_WriteData(0x00);
#endif
}

void Display_PutString(const char *string)
{
    const char *ptr;
    ptr = string;
    while (*ptr) {
        Display_PutChar(*ptr);
        ptr ++;
    }
}

void Display_Printf( uint8_t Row, uint8_t Col, const char *fmt, ... )
{
    char buffer[32];
    va_list arp;

    Display_SetCursor(Row,Col);
    va_start(arp, fmt);
    VSNPRINTF(buffer,sizeof(buffer),fmt,arp);
    va_end(arp);
    Display_PutString(buffer);
}


void Display_Init( void )
{
    Display_InitLowLevel();
    //Display_Reset();

    //Display_UseFrameBuffer = 1;


    Display_WriteCommand(0xE2); // Reset
    Display_WriteCommand(0x40); // Display start line 0
    Display_WriteCommand(0xA1); // SEG reverse
    Display_WriteCommand(0xC0); // Normal COM
    Display_WriteCommand(0xA4); // Disable-->Set all pixel to on
    Display_WriteCommand(0xA6); // Display inverse off
    Display_WriteCommand(0xA2); // Set Bias 1/9 (Duty 1/65)
    Display_WriteCommand(0x2F); // Booster, Regulator and Follower on
    Display_WriteCommand(0x27); // Set contrast
    Display_WriteCommand(0x81);
    Display_WriteCommand(6);
    Display_WriteCommand(0xFA); // Set temperature compensation curve to 0.11%/°C
    Display_WriteCommand(0x93);
    Display_WriteCommand(0xAF); // Display on

#ifdef DISPLAY_USE_FRAMEBUFFER
    Display_FrameBufferPtr = Display_FrameBuffer;
    Display_FrameBufferPtrEnd = Display_FrameBuffer + sizeof(Display_FrameBuffer) - 1;
#endif
    Display_Clear();
    Display_Update();
}


