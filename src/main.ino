#include <FastLED.h>
#include "fl/leds.h"
#include "fl/xymap.h"
#include "globals.h"
#include "fft_utility.h"

CRGB leds[NUM_LEDS];

constexpr CRGB visualizerColor[LED_HEIGHT] = {CRGB::DarkGreen, CRGB::ForestGreen, CRGB::Green, CRGB::YellowGreen, CRGB::Yellow, CRGB::Yellow, CRGB::Red, CRGB::Red};

uint8_t samples[SAMPLE_AMOUNT];
uint8_t RMSBuffer[BUFFER_ARRAY_SIZE] = {0}; // array of RMS values

void addressLED(int x, int y, CRGB color);
uint8_t calculateRMS(uint8_t data[]);
bool isNoiseEvent(uint8_t val);
void flashLEDAlarm();

float executionTime = 0.0;
uint16_t lastTime = 0; //this is always .00 so float is redundant
uint8_t lastBufferIndex = 0;
bool isBuzzerActive = false;
bool isNoiseSensing;
uint16_t buzzerTimer = 0; //keeping it consistent

void setup() {
    pinMode(BUZZER_OUTPUT, OUTPUT);
    pinMode(NOISE_MONITOR_ENABLE, INPUT);
    FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
    FastLED.setBrightness(brightness);
    Serial.begin(9600);
}

void loop() {
    lastTime = millis();
    // two isbuzzeractive tests can be moved to one at the bottom bc 0th iteration 
    // is false at all times.
    isNoiseSensing = digitalRead(NOISE_MONITOR_ENABLE);

    for (uint16_t i = 0; i < SAMPLE_AMOUNT; i++) // keeping i 16 bit just in case sample amnt needs increasing
    {
        if (frequencyTest)
        {
            float samplePoint = 80 * sin(2 * 3.1415 * (i/samplingRate) * testFrequency) + 128;
            samples[i] = samplePoint;
        }
        else if (!isBuzzerActive)
        {
            // 0-1023 -> 0-255 via bit shift 
            samples[i] = analogRead(AUDIO_INPUT) >> 2;
        }
        else 
        {
            samples[i] = 127; // reset to zero val;
        }
    }

    if (isNoiseSensing){
        RMSBuffer[lastBufferIndex] = calculateRMS(samples);
        lastBufferIndex++;

        if (lastBufferIndex > BUFFER_ARRAY_SIZE - 1)
        {
            lastBufferIndex = 0;
        } 

        if (isNoiseEvent(RMSBuffer[lastBufferIndex]))
        {
            isBuzzerActive = true;
            buzzerTimer = buzzerDuration;
        }
    } else {
        it_fft(samples);
    }

    // if in noise sensing mode, display horizontally the noise value
    uint8_t width = NUM_LEDS / LED_HEIGHT;
    uint8_t lineWidth = 0;
    if (isNoiseSensing)
    {
        // map 0-255 to the width of the LED, one dimensional representation
        lineWidth = (RMSBuffer[lastBufferIndex]*noiseLevelDisplayScale) / (256 / width);
    }
    for (int x = 0; x < width; x++)
    {
        // map 0-255 to 0-7;
        uint8_t lineHeight = 0;
        if (isNoiseSensing)
        {
            // TODO: change vertical line color to horizontal;
            lineHeight = (x < lineWidth) ? LED_HEIGHT : 0;
        }
        else
        {
            int y = averageData(samples, x, SAMPLE_AMOUNT / width) / (255/LED_HEIGHT);
            lineHeight = y;
        }
        // draw line 
        // LED_HEIGHT to test
        for (int drawHeight = 0; drawHeight < lineHeight; drawHeight++)
        {
            addressLED((width - 1) - x, drawHeight, visualizerColor[drawHeight]);
        }
    }   

    if (frequencyTest)
    {
        Serial.println("Freq(Hz),Magnitude");
        for(uint16_t i = 0; i < SAMPLE_AMOUNT; i++)
        {
            Serial.print(i*samplingRate/SAMPLE_AMOUNT/2);
            Serial.print(",");
            Serial.print(samples[i]);
            Serial.println();
        }
        delay(1000);
    }

    if (isBuzzerActive)
    {
        Serial.print("Flashing red.....\n");
        flashLEDAlarm();
        tone(BUZZER_OUTPUT, buzzerTone);
        buzzerTimer -= (millis() - lastTime);
        if (buzzerTimer <= 0)
        {
            isBuzzerActive = false;
            noTone(BUZZER_OUTPUT);
            Serial.print("Stopped Flashing.....\n");
            FastLED.clear();
        }
    }
}

void addressLED(int x, int y, CRGB color)
{
    int index = 0;
    // account for the fact that LEDs are indexed in alternating directions
    if ((x + 1) % 2 == 0)
    {
        index = ((x * LED_HEIGHT)) + (LED_HEIGHT - 1) - y;
    }
    else
    {
        index = ((x * LED_HEIGHT)) + y;
    }
    leds[index] = color;
}

uint8_t calculateRMS(uint8_t data[])
{
    uint32_t sum = 0; // sum of n^2 for all samples can be up to 128^3
    for (int i = 0; i < SAMPLE_AMOUNT; i++)
    {
        int16_t val = data[i] - 127;
        sum += val*val;
    }
    sum /= SAMPLE_AMOUNT;
    return sqrt(sum);
}

// if it's greater than 1/2 RMS samples and above the threshold, it is considered a noise event 
bool isNoiseEvent(uint8_t val)
{
    uint8_t lessers = 0;

    for (uint8_t i = 0; i < BUFFER_ARRAY_SIZE; i++)
    {

        if (RMSBuffer[i] < val){
            lessers++;
        }
    }

    return (lessers >= BUFFER_ARRAY_SIZE/2) && (val > noiseThreshold);
}

void flashLEDAlarm() {
	static uint8_t curr = 0;
	static int8_t x = 20; // 8bit works cause max is 20
	curr += x; // scale brightness for slower effect
	if (curr == 0 || curr == 20) x = -x;

	fill_solid(leds, NUM_LEDS, CRGB::Red);
	FastLED.setBrightness(curr);
	FastLED.show();
}
