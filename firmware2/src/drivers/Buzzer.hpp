#ifndef WLDC_BUZZER_DRIVER_H
#define WLDC_BUZZER_DRIVER_H

#define BZ_PIN PB1
#define BZ_MAX_VOICES  2

class Buzzer {
protected:

  volatile uint16_t phase[BZ_MAX_VOICES];
  volatile uint16_t step[BZ_MAX_VOICES];
  bool running = false;

  void setup_timer1(){
    cli();

    // Fast PWM 8-bit, OC1A disconnected until a voice starts (see start())
    TCCR1A = (1 << WGM10);
    TCCR1B = (1 << WGM12) | (1 << CS10);

    OCR1A = 0;

    // Interrupt stays off while silent
    TIMSK1 = 0;

    sei();
  }

  // Timer1 only runs while some voice is playing: when silent, it would otherwise
  // keep firing the sample interrupt and pulsing the pin for nothing.
  void start(){
    if(running) return;
    running = true;
    TCCR1A |= (1 << COM1A1);    // connect the PWM to the pin
    TIMSK1 |= (1 << OCIE1A);    // sample interrupt
  }

  void stop(){
    if(!running) return;
    running = false;
    TIMSK1 &= ~(1 << OCIE1A);
    TCCR1A &= ~(1 << COM1A1);   // the pin falls back to PORTB...
    PORTB &= ~(1 << BZ_PIN);    // ...which is held LOW
    OCR1A = 0;
  }

  // Start or stop Timer1 depending on whether any voice is still sounding
  void update_running(){
    for (uint8_t i = 0; i < BZ_MAX_VOICES; i++)
      if(step[i] != 0){ start(); return; }
    stop();
  }
  
  uint16_t calc_freq_to_step(float frequency){
    return (uint32_t)(frequency * 65536.0 / 31250.0);
  }

public:
  void begin(){
    // Pin Mode
    DDRB |= (1 << BZ_PIN);

    for (uint8_t i = 0; i < BZ_MAX_VOICES; i++) {
      phase[i] = 0;
      step[i]  = 0;
    }

    setup_timer1();
  }
  
  void tone(uint16_t frequency_hz, uint8_t voice = 0){
    // Serial.print("Buzzer::tone frequency_hz=");
    // Serial.print(frequency_hz);
    // Serial.print(", voice=");
    // Serial.print(voice);
    // Serial.println(";");

    step[voice] = calc_freq_to_step(frequency_hz);
    update_running();
  }

  void mute(){
    for (uint8_t i = 0; i < BZ_MAX_VOICES; i++)
      mute(i);
  }

  void mute(uint8_t voice){
    step[voice] = 0;
    phase[voice] = 0;
    update_running();
  }

  void run(){
    uint16_t sum = 0;

    // ---- Generate + Mix all voices ----
    for (uint8_t i = 0; i < BZ_MAX_VOICES; i++){
        phase[i] += step[i];

        // Square wave from MSB
        sum += (phase[i] & 0x8000) ? 255 : 0;
    }

    // ---- Scale to 0–255 ----
    uint16_t mix = ((sum / BZ_MAX_VOICES) * 128) >> 8;

    OCR1A = mix;
  };
};

Buzzer buzzer;

ISR(TIMER1_COMPA_vect) {
  buzzer.run();
}

#endif
