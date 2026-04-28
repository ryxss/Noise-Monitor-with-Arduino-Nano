#define MIC_PIN    A0
#define BAUD_RATE  115200
#define SAMPLE_RATE 8000
volatile uint8_t g_sample= 128;
volatile bool    g_ready= false;

ISR(TIMER1_COMPA_vect) {
  g_sample = analogRead(MIC_PIN) >> 2;
  g_ready  = true;
}

void setup() {
  Serial.begin(BAUD_RATE);
  ADCSRA = (ADCSRA & ~0x07) | 0x06;
  cli();
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1  = 0;
  OCR1A  = (F_CPU / (8UL * SAMPLE_RATE)) - 1; 
  TCCR1B |= (1 << WGM12);// CTC mode
  TCCR1B |= (1 << CS11);
  TIMSK1 |= (1 << OCIE1A);
  sei();
}

void loop() {
  if (g_ready) {
    g_ready = false;
    Serial.write(g_sample); //sending
  }
}
