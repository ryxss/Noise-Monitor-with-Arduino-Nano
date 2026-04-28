#include <Arduino.h>
#ifndef GLOBALS_H
#define GLOBALS_H


#define AUDIO_INPUT A0
#define NOISE_MONITOR_ENABLE 3
#define BUZZER_OUTPUT 4
#define LED_PIN 2
#define NUM_LEDS 256
#define LED_HEIGHT 8
#define SAMPLE_AMOUNT 128
#define BUFFER_ARRAY_SIZE 8

//constexpr is probably faster cause evaled at compilation instead of runtime

constexpr int8_t inputGain = 1; // NOTE: changing this causes reduced performance, likely due to added casting :changed it to 8bit int lets see
constexpr float noiseLevelDisplayScale = 4; // scales RMS value when displaying
constexpr float spectrumMagScale = 1.2;
constexpr uint16_t samplingRate = 9600; // determined by experimentation; this is better as unsigned int for our purposes
constexpr uint8_t brightness = 20; // <= 20 will give keep current load under 1 amp
constexpr uint8_t noiseThreshold = 48; // RMS value that must be reached for a noise event to be considered loud enough
const uint16_t buzzerDuration = 500; // ms; also better as unsigned int
const uint16_t buzzerTone = 1000;
// color array is now in main whre its used to avoid including led lib here
// debugging
constexpr bool frequencyTest = false;
constexpr float testFrequency = 200;

// stored in flash to save memory
// in fft_util, we cast the result to int16_t anyway & |val|<=1000 ; is it referenced somehwere where it needs to be
// int?
const int16_t intsine128[128] PROGMEM = {
0,
-49,-98,-146,-195,-242,-290,-336,-382,-427,-471,
-514,-555,-595,-634,-671,-707,-740,-773,-803,-831,
-857,-881,-903,-923,-941,-956,-970,-980,-989,-995,
-998,-1000,-998,-995,-989,-980,-970,-956,-941,-923,
-903,-881,-857,-831,-803,-773,-740,-707,-671,-634,
-595,-555,-514,-471,-427,-382,-336,-290,-242,-195,
-146,-98,-49,0,49,98,146,195,242,290,
336,382,427,471,514,555,595,634,671,707,
740,773,803,831,857,881,903,923,941,956,
970,980,989,995,998,1000,998,995,989,980,
970,956,941,923,903,881,857,831,803,773,
740,707,671,634,595,555,514,471,427,382,
336,290,242,195,146,98,49
};

const int16_t intcosine128[128] PROGMEM = {
1000,
998,995,989,980,970,956,941,923,903,881,
857,831,803,773,740,707,671,634,595,555,
514,471,427,382,336,290,242,195,146,98,
49,0,-49,-98,-146,-195,-242,-290,-336,-382,
-427,-471,-514,-555,-595,-634,-671,-707,-740,-773,
-803,-831,-857,-881,-903,-923,-941,-956,-970,-980,
-989,-995,-998,-1000,-998,-995,-989,-980,-970,-956,
-941,-923,-903,-881,-857,-831,-803,-773,-740,-707,
-671,-634,-595,-555,-514,-471,-427,-382,-336,-290,
-242,-195,-146,-98,-49,0,49,98,146,195,
242,290,336,382,427,471,514,555,595,634,
671,707,740,773,803,831,857,881,903,923,
941,956,970,980,989,995,998
};

#endif
