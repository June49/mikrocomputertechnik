#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include "driverlib/inc/hw_types.h"
#include "driverlib/inc/hw_memmap.h"
#include "driverlib/inc/hw_ints.h"
#include "driverlib/inc/hw_i2c.h"
#include "driverlib/inc/hw_common_reg.h"
#include "driverlib/rom.h"
#include "driverlib/rom_map.h"
#include "driverlib/utils.h"
#include "driverlib/pin.h"
#include "microlib/inc/i2c.h"
#include "microlib/inc/uart.h"
#include "microlib/inc/audiocodec.h"
#include "microlib/inc/ti3110.h"
#include "microlib/inc/delay.h"

//static uint8_t AudioCodec_Page;

static uint8_t AudioCodec_RegWrite( uint8_t RegAddr, uint8_t RegValue, uint8_t ReadMask) {
    uint8_t DataTx[2];

    DataTx[0] = RegAddr;
    DataTx[1] = RegValue;

    //PRINTF("AudioCodec: Reg %x write %x\n", RegAddr, RegValue );

    if( I2c_Transmit(CODEC_I2C_SLAVE_ADDR, DataTx, 2, NULL, 0) != I2C_OK ) {
        PRINTF("Error: AudioCodec: I2C: Can't write\n");
        return AUDIO_ERROR_I2C;
    }
    // No readback:
    /*
    uint8_t RegValueRead;
    if( ReadMask != 0 ) {
        UtilsDelay(27000);
        //UtilsDelay(100000);
        if( I2c_Transmit(CODEC_I2C_SLAVE_ADDR, &RegAddr, 1, &RegValueRead, 1) != I2C_OK ) {
            PRINTF("Error: AudioCodec: I2C: Can't read\n");
            return AUDIO_ERROR_I2C;
        }
        if( (RegValue&ReadMask) != (RegValueRead&ReadMask) ) {
            PRINTF("Error: AudioCodec: I2C: Page %x, Reg %x: Read write mismatch: write: %d vs read: %d\n",
                   AudioCodec_Page, RegAddr, RegValue&ReadMask, RegValueRead&ReadMask );
            return AUDIO_ERROR_I2C;
        }
    }
    */
    return AUDIO_OK;
}

static uint8_t AudioCodec_PageSelect( uint8_t  PageAddress) {
    //AudioCodec_Page = PageAddress;
    //PRINTF("AudioCodec: Select Page %d\n", PageAddress );
    return AudioCodec_RegWrite(TI3110_PAGE_SEL_REG, PageAddress, 0xff);
}


uint8_t AudioCodec_Reset( void ) {
    uint8_t Status;
    if( (Status=AudioCodec_PageSelect(TI3110_PAGE_0)) != AUDIO_OK ) {
        return Status;
    }
    if( (Status=AudioCodec_RegWrite(TI3110_SW_RESET_REG, 0x01, 0xfe)) != AUDIO_OK ) {
        return Status;
    }
    DelayMs(50);
    return AUDIO_OK;
}

/*
static uint8_t AudioCodec_Write( uint8_t Count, ... ) {
    va_list arp;
    uint8_t i, Arg;
    uint8_t DataTx[8];
    va_start(arp, Count);
    for(i=0;i<Count;i++) {
        Arg=va_arg(arp,uint8_t);
        PRINTF(" %x", Arg);
        DataTx[i] = Arg;
    }
    PRINTF("\n");
    va_end(arp);
    if( I2c_Transmit(CODEC_I2C_SLAVE_ADDR, DataTx, Count, NULL, 0) != I2C_OK ) {
        PRINTF("Error: AudioCodec: I2C: Can't write\n");
        return AUDIO_ERROR_I2C;
    }
    return AUDIO_OK;
}

void Audio_Codec_InitTest( uint16_t SamplingFrequency ) {
    uint32_t BitClk = 0;
    uint8_t P=0, R=0, J=0, NDAC=0, MDAC=0, NADC=0, MADC=0, AOSR=0;
    uint16_t D=0, DOSR=0;

    BitClk = 16 * 2 * SamplingFrequency;
    if( BitClk == 512000 ) { // 16*2*16000
        P = 1;
        R = 4;
        J = 42;
        NDAC = 14;
        MDAC = 1;
        DOSR = 384;
        NADC = 21;
        MADC = 2;
        AOSR = 128;
    } else if( BitClk == 705600 ) { // 16*2*22050
        P = 1;
        R = 3;
        J = 40;
        NDAC = 3;
        MDAC = 5;
        DOSR = 128;
        NADC = 3;
        MADC = 5;
        AOSR = 128;
    } else if( BitClk == 1411200 ) { // 16*2*44100
        P = 1;
        R = 3;
        //J = 20;
        J = 40;
        NDAC = 3;
        MDAC = 5;
        DOSR = 128;
        NADC = 3;
        MADC = 5;
        AOSR = 128;
    }

    AudioCodec_Write(2,0x00,0x00); // Select Page 0
    AudioCodec_Write(2,0x01,0x01); // Software reset
    MSEC_DELAY(100);

    // AudioCodec_Write(2,0x04,0x03);  // PLL_clkin = MCLK, codec_clkin = PLL_CLK
    AudioCodec_Write(2,0x04,(1<<2) | 3); // PLL_clkin = BCLK, codec_clkin = PLL_CLK
    //AudioCodec_Write(2,0x05,0x91); // PLL Power up, P = 1, R = 1
    AudioCodec_Write(2,0x05,(1<<7)|(P<<4)|R); // PLL Power up, setting P and R
    //AudioCodec_Write(2,0x06,0x08); // J = 8
    AudioCodec_Write(2,0x06,J); // setting J
    //AudioCodec_Write(3,0x07,0x00,0x00); // D = 0000, D(13:8) = 0, D(7:0) = 0
    AudioCodec_Write(3,0x07,D>>8,D&0xff); // Setting D
    AudioCodec_Write(2,0x1B,0x00); // Mode is I2S, Wordlength is 16
    //AudioCodec_Write(2,0x0B,0x84); // NDAC is powered up and set to 4
    //AudioCodec_Write(2,0x0C,0x84); // MDAC is powered up and set to 4
    AudioCodec_Write(2,0x0B,(1<<7)|NDAC); // NDAC is powered up and set
    AudioCodec_Write(2,0x0C,(1<<7)|MDAC); // MDAC is powered up and set
    //AudioCodec_Write(3,0x0D,0x00,0x80); // DOSR = 128, DOSR(9:8) = 0, DOSR(7:0) = 128
    AudioCodec_Write(3,0x0D,(DOSR>>8),(DOSR&0xff)); // Setting DOSR

    AudioCodec_Write(2,0x74,0x00); // DAC => volume control thru pin disable
    AudioCodec_Write(2,0x44,0x00); // DAC => DRC disable,
    AudioCodec_Write(2,0x41,0xD4); // DAC => -22 db gain left
    AudioCodec_Write(2,0x42,0xD4); // DAC => -22 db gain right

    AudioCodec_Write(2,0x00,0x01); // Select Page 1
    AudioCodec_Write(2,0x21,0x4E); // De-pop, Power on = 800 ms, Step time = 4 ms
    AudioCodec_Write(2,0x1F,0xC2); // HPL and HPR powered up
    AudioCodec_Write(2,0x23,0x44); // LDAC routed to HPL, RDAC routed to HPR
    AudioCodec_Write(2,0x28,0x06); // HPL unmute and gain = 0db
    AudioCodec_Write(2,0x29,0x06); // HPR unmute and gain = 0db
    AudioCodec_Write(2,0x2A,0x1C); // Unmute Class-D Left
    AudioCodec_Write(2,0x2B,0x1C); // Unmute Class-D Right
    AudioCodec_Write(2,0x20,0xC6); // Power-up Class-D drivers
    AudioCodec_Write(2,0x24,0x92); // Enable HPL output analog volume, set = -9 dB
    AudioCodec_Write(2,0x25,0x92); // Enable HPR output analog volume, set = -9 dB
    AudioCodec_Write(2,0x26,0x92); // Enable HPL output analog volume, set = -9 dB
    AudioCodec_Write(2,0x27,0x92); // Enable HPR output analog volume, set = -9 dB

    AudioCodec_Write(2,0x00,0x00); // Select Page 0
    // Select DAC DSP Processing Block PRB_P11
    //AudioCodec_Write(2,0x3C,0x0B);
    //AudioCodec_Write(2,0x00,0x08);
    //AudioCodec_Write(2,0x01,0x04);
    //AudioCodec_Write(2,0x00,0x00);


    AudioCodec_Write(2,0x3F,0xD6); // Powerup DAC left and right channels (soft step disable)
    AudioCodec_Write(2,0x40,0x00); // Unmute DAC left and right channels
}
*/

uint8_t AudioCodec_Config( uint16_t SamplingFrequency ) {
    uint32_t BitClk = 0;
    uint8_t P=0, R=0, J=0, NDAC=0, MDAC=0, NADC=0, MADC=0, AOSR=0;
    uint16_t D=0, DOSR=0;
    AudioCodec_PageSelect(TI3110_PAGE_0);
    // Set I2S Mode and Word Length
    AudioCodec_RegWrite(TI3110_CODEC_IF_CTRL_REG, 0x00, 0xff);    // Reg 0x1b: 16bit, I2S, BCLK is input to the device, WCLK is input to the device

    BitClk = 16 * 2 * SamplingFrequency;
    if( BitClk == 512000 ) { // 16*2*16000
        P = 1;
        R = 4;
        J = 42;
        NDAC = 14;
        MDAC = 1;
        DOSR = 384;
        NADC = 21;
        MADC = 2;
        AOSR = 128;
    } else if( BitClk == 705600 ) { // 16*2*22050
        P = 1;
        R = 3;
        J = 40;
        NDAC = 3;
        MDAC = 5;
        DOSR = 128;
        NADC = 3;
        MADC = 5;
        AOSR = 128;
    } else if( BitClk == 1411200 ) { // 16*2*44100
        P = 1;
        R = 3;
        J = 20;
        NDAC = 3;
        MDAC = 5;
        DOSR = 128;
        NADC = 3;
        MADC = 5;
        AOSR = 128;
    } else {
        PRINTF("Error: AudioCodec: BitClk %d not supported!\n", BitClk );
    }

    AudioCodec_PageSelect(TI3110_PAGE_0);
    AudioCodec_RegWrite(TI3110_CLK_MUX_REG, (1<<2)|(3), 0xff);             // Reg 0x04: PLL_CLKIN=BCLK, CODEC_CLKIN=PLL_CLK
    AudioCodec_RegWrite(TI3110_CLK_PLL_P_R_REG, 0x80 | (P<<4) | R, 0xff);  // Reg 0x05: PLL is powered up, P, R
    AudioCodec_RegWrite(TI3110_CLK_PLL_J_REG, J, 0xff);                    // Reg 0x06: J
    AudioCodec_RegWrite(TI3110_CLK_PLL_D_MSB_REG, D>>8, 0xff);             // Reg 0x07: D (MSB)
    AudioCodec_RegWrite(TI3110_CLK_PLL_D_LSB_REG, D&0xff, 0xff);           // Reg 0x08: D (LSB)

    AudioCodec_RegWrite(TI3110_CLK_NDAC_REG, 0x80 | NDAC, 0xff);   // Reg 0x0b: NDAC divider powered up
    AudioCodec_RegWrite(TI3110_CLK_MDAC_REG, 0x80 | MDAC, 0xff);   // Reg 0x0c: MDAC divider powered up
    AudioCodec_RegWrite(TI3110_DAC_OSR_MSB_REG, DOSR>>8, 0xff);    // Reg 0x0d: DOSR (MSB)
    AudioCodec_RegWrite(TI3110_DAC_OSR_LSB_REG, DOSR&0xff, 0xff);  // Reg 0x0e: DOSR (LSB)

    AudioCodec_RegWrite(TI3110_CLK_NADC_REG, 0x80 | NADC, 0xff);   // Reg 0x12: NADC divider powered up, NADC
    AudioCodec_RegWrite(TI3110_CLK_MADC_REG, 0x80 | MADC, 0xff);   // Reg 0x13: MADC divider powered up, MADC
    AudioCodec_RegWrite(TI3110_ADC_OSR_REG, AOSR, 0xff);           // Reg 0x14: AOSR


    AudioCodec_RegWrite(TI3110_DAC_DATA_SETUP_REG, (3<<6) | (1<<4) | (1<<2), 0xff ); // Reg 0x3f: Power up DAC and set left+right channel
    AudioCodec_RegWrite(TI3110_DAC_VOL_CTRL_REG, 0, 0xff ); // Reg 0x40: Unmute DAC left+right

    AudioCodec_PageSelect(TI3110_PAGE_1);        //Select Page 1
    AudioCodec_RegWrite(TI3110_HP_DRIVER_REG, (3<<6) | (1<<2), 0xff ); // Reg 0x1f: Power up hp driver (left+right), set reserved bit
    AudioCodec_RegWrite(TI3110_SPK_AMPLIFIER_REG, (3<<6) | (3<<1), 0xff ); // Reg 0x20: Power up spk driver (left+right), set reserved bit
    AudioCodec_RegWrite(TI3110_DAC_OUTPUT_MIXER_REG, (1<<6) | (1<<2), 0xff ); //Reg 0x23: DAC routed to channel mixer amplifier

    return AUDIO_OK;
}

uint8_t AudioCodec_SetDacVolume( int8_t Volume ) {
    uint8_t VolumeReg = 0;

    if( Volume > 28) {
        Volume = 28;
    } else if( Volume < -127) {
        Volume = -127;
    }
    VolumeReg = Volume;

    //PRINTF("Volume: %d --> reg: %d\n\r", Volume, VolumeReg );
    AudioCodec_PageSelect(TI3110_PAGE_0);
    AudioCodec_RegWrite(TI3110_LEFT_VOL_DAC_REG, VolumeReg, 0xff );
    AudioCodec_RegWrite(TI3110_RIGHT_VOL_DAC_REG, VolumeReg, 0xff );
    return AUDIO_OK;
}

uint8_t AudioCodec_SetSpeakerVolume( uint8_t Volume ) {
    uint8_t VolumeReg = 0;

    if( Volume > 116) {
        Volume = 116;
    }
    VolumeReg = 116 - Volume;

    //PRINTF("Volume: %d --> reg: %d\n\r", Volume, VolumeReg );
    AudioCodec_PageSelect(TI3110_PAGE_1);
    AudioCodec_RegWrite(TI3110_LEFT_VOL_SPK_REG, VolumeReg | (1<<7), 0xff );
    AudioCodec_RegWrite(TI3110_RIGHT_VOL_SPK_REG, VolumeReg | (1<<7), 0xff );
    return AUDIO_OK;
}

uint8_t AudioCodec_SetSpeakerMute( void ) {
    uint8_t VolumeReg = 0x7f;
    AudioCodec_PageSelect(TI3110_PAGE_1);
    AudioCodec_RegWrite(TI3110_LEFT_VOL_SPK_REG, VolumeReg, 0xff );
    AudioCodec_RegWrite(TI3110_RIGHT_VOL_SPK_REG, VolumeReg, 0xff );
    return AUDIO_OK;
}

uint8_t AudioCodec_SetSpeakerGain( uint8_t Gain ) {
    uint8_t RegValue = (Gain<<3) | (1<<2); // Unmut and set gain
    AudioCodec_PageSelect(TI3110_PAGE_1);
    AudioCodec_RegWrite(TI3110_LEFT_SPK_DRIVER_REG, RegValue, 0xfe );
    AudioCodec_RegWrite(TI3110_RIGHT_SPK_DRIVER_REG, RegValue, 0xfe );
    return AUDIO_OK;
}

uint8_t AudioCodec_SetHeadphoneVolume( uint8_t Volume ) {
    uint8_t VolumeReg = 0;

    if( Volume > 116) {
        Volume = 116;
    }
    VolumeReg = 116 - Volume;

    //PRINTF("Volume: %d --> reg: %d\n\r", Volume, VolumeReg );
    AudioCodec_PageSelect(TI3110_PAGE_1);
    AudioCodec_RegWrite(TI3110_LEFT_VOL_HP_REG, VolumeReg | (1<<7), 0xff );
    AudioCodec_RegWrite(TI3110_RIGHT_VOL_HP_REG, VolumeReg | (1<<7), 0xff );
    return AUDIO_OK;
}

uint8_t AudioCodec_SetHeadphoneMute( void ) {
    uint8_t VolumeReg = 0x7f;
    AudioCodec_PageSelect(TI3110_PAGE_1);
    AudioCodec_RegWrite(TI3110_LEFT_VOL_HP_REG, VolumeReg, 0xff );
    AudioCodec_RegWrite(TI3110_RIGHT_VOL_HP_REG, VolumeReg, 0xff );
    return AUDIO_OK;
}

uint8_t AudioCodec_SetHeadphoneGain( uint8_t Gain ) {
    uint8_t RegValue = (Gain<<3) | (1<<2); // Unmute and set gain
    AudioCodec_PageSelect(TI3110_PAGE_1);
    AudioCodec_RegWrite(TI3110_LEFT_HP_DRIVER_REG, RegValue, 0xff );
    AudioCodec_RegWrite(TI3110_RIGHT_HP_DRIVER_REG, RegValue, 0xff );
    return AUDIO_OK;
}


