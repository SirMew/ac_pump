#include <arduino-timer.h>

#define HEART_BEAT_PIN LED_BUILTIN
#define PUMP_CONTROL_PIN 3 //N-Channel MOSFET
#define BUZZER_PIN 8 //passive buzzer
#define WATER_SENSOR_PIN A0
#define HIGH_WATER_LEVEL 1024
#define LOW_WATER_LEVEL 250

bool is_pump_on = false;

//timer creation
Timer<4> timer;

// Heartbeat callback handler
volatile bool heartbeat(void *){
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN)); // toggle the LED
  return true; // repeat? true
}

// pump off
void pump_off(){
  digitalWrite(PUMP_CONTROL_PIN, LOW);
  buzzer_off();
  is_pump_on = false;
}

// pump on
void pump_on(){
  digitalWrite(PUMP_CONTROL_PIN, HIGH);
  buzzer_on();
  is_pump_on = true;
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
}

void loop() {
  //poll water sensor: of water level is high and pump is off call pump_on()
  if ((analogRead(WATER_SENSOR_PIN) >= HIGH_WATER_LEVEL) && !is_pump_on){
    pump_on();
  }
  if ((analogRead(WATER_SENSOR_PIN) <= LOW_WATER_LEVEL) && is_pump_on){
    pump_off();
  }
  timer.tick();
}