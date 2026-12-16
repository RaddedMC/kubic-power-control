/**
 * KubicPowerControl
 *
 * Power controller for an industrial motherboard-based PC that doesn't have a 24-pin connector
 * 
 * Radded
 */

/* -- INCLUDE -- */
#include "Arduino.h"

/* -- DEFINE -- */

// - Hardware - //
// PSU
#define PS_ON_PIN 2 // Short-pin
#define PWR_GOOD_PIN 3
// Motherboard
#define MB_PWR_BTN 4 // Short-pin
#define MB_RST_BTN 5 // Short-pin
#define MB_PWR_LED 6
// Buttons
#define SRC_PWR_BTN 7
#define SRC_RST_BTN 8
// LEDs
#define LED_0 9 // Power button state
#define LED_1 10 // Reset button state
#define LED_2 11 // MB Power LED state
#define LED_3 12 // PSU Power good state
#define LED_4 A0 // Desired state (> 0)

// - Globals - //
#define DESIRED_STATE_ON 1
#define DESIRED_STATE_OFF 0
#define DESIRED_STATE_SLEEP 2

int desiredState = 0;
int count = 0;
boolean pwr_btn_state = false;

void setShortPinState(boolean desiredState, int pinId)
{
  if (desiredState) {
    // Pull the desired pin low
    digitalWrite(pinId, LOW);
    pinMode(pinId, OUTPUT);
  } else {
    // Bring the desired pin to High-Z
    pinMode(pinId, INPUT);
  }
}

void setup()
{
  // Short-pins (set as output, write low)
  setShortPinState(false, PS_ON_PIN);
  setShortPinState(false, MB_PWR_BTN);
  setShortPinState(false, MB_RST_BTN);

  // Normal inputs
  pinMode(MB_PWR_LED, INPUT);
  pinMode(PWR_GOOD_PIN, INPUT);

  // Normal outputs
  pinMode(LED_0, OUTPUT);
  pinMode(LED_1, OUTPUT);
  pinMode(LED_2, OUTPUT);
  pinMode(LED_3, OUTPUT);
  pinMode(LED_4, OUTPUT);
}

void loop()
{
  pwr_btn_state = digitalRead(MB_PWR_BTN);

  if (pwr_btn_state) {
    count++;
  }

  switch(count % 5) {
    case 0:
      digitalWrite(LED_0, true);
      digitalWrite(LED_1, false);
      digitalWrite(LED_2, false);
      digitalWrite(LED_3, false);
      digitalWrite(LED_4, false);
      break;
    case 1:
      digitalWrite(LED_0, false);
      digitalWrite(LED_1, true);
      digitalWrite(LED_2, false);
      digitalWrite(LED_3, false);
      digitalWrite(LED_4, false);
      break;
    case 2:
      digitalWrite(LED_0, false);
      digitalWrite(LED_1, false);
      digitalWrite(LED_2, true);
      digitalWrite(LED_3, false);
      digitalWrite(LED_4, false);
      break;
    case 3:
      digitalWrite(LED_0, false);
      digitalWrite(LED_1, false);
      digitalWrite(LED_2, false);
      digitalWrite(LED_3, true);
      digitalWrite(LED_4, false);
      break;
    case 4:
      digitalWrite(LED_0, false);
      digitalWrite(LED_1, false);
      digitalWrite(LED_2, false);
      digitalWrite(LED_3, false);
      digitalWrite(LED_4, true);
      break;
  }

}