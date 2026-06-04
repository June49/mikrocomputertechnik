#ifndef _DISPLAY_H_
#define _DISPLAY_H_

void Display_Init( void );
void Display_Clear( void );
void Display_SetCursor( uint8_t Row, uint8_t Col );
void Display_PutString( const char *string );
void Display_PutChar( const char character );
void Display_Printf( uint8_t Row, uint8_t Col, const char *fmt, ... );
void Display_SetPixel( int16_t x, int16_t y, uint16_t Color );
void Display_DrawLine( int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t Color);
void Display_DrawLineThick( int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t thickness, uint16_t Color );
//void Display_DrawLineThickSimple(int x0, int y0, int x1, int y1, int thickness, uint16_t Color, THICKNESS_MODE_TypeDef mode);
void Display_DrawRect( int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t Color);
void Display_FillRect( int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t Color);
void Display_DrawCircle( int16_t x, int16_t y, int16_t Radius, uint16_t Color);
void Display_FillCircle( int16_t x, int16_t y, int16_t Radius, uint16_t Color);

void Display_Update( void );
#endif
