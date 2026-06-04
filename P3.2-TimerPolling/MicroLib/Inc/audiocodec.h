#ifndef _AUDIOCODEC_H_
#define _AUDIOCODEC_H_

#define AUDIO_CODEC_SPK_VOL_MAX   116
#define AUDIO_CODEC_HP_VOL_MAX    116

#define AUDIO_OK         0
#define AUDIO_ERROR_I2C  1

uint8_t AudioCodec_Reset( void );
uint8_t AudioCodec_Config( uint16_t SamplingFrequency );
uint8_t AudioCodec_SetDacVolume( int8_t Volume );
uint8_t AudioCodec_SetSpeakerVolume( uint8_t Volume );
uint8_t AudioCodec_SetSpeakerMute( void );
uint8_t AudioCodec_SetSpeakerGain( uint8_t Gain );
uint8_t AudioCodec_SetHeadphoneVolume( uint8_t Volume );
uint8_t AudioCodec_SetHeadphoneMute( void );
uint8_t AudioCodec_SetHeadphoneGain( uint8_t Gain );

#endif
