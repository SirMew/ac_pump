#include <arduino-timer.h>

#define heart_beat_pin LED_BUILTIN

const unsigned long PERIOD_MS = 60UL * 60UL * 1000UL;  // 60 minutes
const unsigned long RUN_TIME_MS    =  5UL * 60UL * 1000UL;  // 5 minutes
int MOSFET = 9;

//timer creation
Timer<4> timer;

// Heartbeat LED for MCU
volatile bool heartbeat(void *){
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN)); // toggle the LED
  return true; // repeat? true
}

volatile bool pump_off(void *){
  //TO DO: Disable pump
  digitalWrite(MOSFET_PIN, LOW);
  return false;
}

volatile bool pump_on(void *){
  //TO DO: Enable pump
  digitalWrite(MOSFET_PIN, HIGH);
  timer.in(RUN_TIME_MS, pump_off);
  return true;
}

void setup() {
  // Set all the motor control pins to outputs
  pinMode(MOSFET, OUTPUT);
  pinMode(HEART_BEAT_PIN, OUTPUT);
  timer.every(1000, heartbeat);
  timer.every(PERIOD_MS, pump_on);
}

void loop() {
  timer.tick();
}