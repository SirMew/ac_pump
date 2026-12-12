#include <arduino-timer.h>

#define HEART_BEAT_PIN LED_BUILTIN
#define PUMP_CONTROL_PIN 3 //N-Channel MOSFET
#define BUZZER_PIN 8 //passive buzzer

const unsigned long PERIOD_MS = 60UL * 60UL * 1000UL;  // 60 minutes
const unsigned long RUN_TIME_MS    =  5UL * 60UL * 1000UL;  // 5 minutes


//timer creation
Timer<4> timer;

// Heartbeat callback handler
volatile bool heartbeat(void *){
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN)); // toggle the LED
  return true; // repeat? true
}

// pump off callback handler
volatile bool pump_off(void *){
  digitalWrite(PUMP_CONTROL_PIN, LOW);
  buzzer_off();
  return false;
}

// pump on callback handler
volatile bool pump_on(void *){
  digitalWrite(PUMP_CONTROL_PIN, HIGH);
  buzzer_on();
  timer.in(RUN_TIME_MS, pump_off);
  return true;
}

// Passive buzzer
void buzzer_on(){
  tone(BUZZER_PIN, 1000);
}

void buzzer_off(){
  noTone(BUZZER_PIN);
}

void setup() {
  // Set all the motor control pins to outputs
  pinMode(PUMP_CONTROL_PIN, OUTPUT);
  pinMode(HEART_BEAT_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  timer.every(1000, heartbeat);
  timer.every(PERIOD_MS, pump_on);
}

void loop() {
  timer.tick();
}