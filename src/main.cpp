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
#define PWR_GOOD_PIN 3 // Input, high when on, low when off
// Motherboard
#define MB_PWR_BTN 4 // Short-pin
#define MB_RST_BTN 5 // Short-pin
#define MB_PWR_LED 6 // Pullup input, high when on, low when off
// Buttons
#define SRC_PWR_BTN 7 // Pulldown
#define SRC_RST_BTN 8 // Pulldown
// LEDs
#define LED_0 9 // Desired state (> 0)
#define LED_1 10 // MB power button state
#define LED_2 11 // PS_ON signal
#define LED_3 12 // PSU Power good state
#define LED_4 A0 // MB Power LED state

// - Globals - //

// Delays
#define PSU_SHUTDOWN_WAIT 10000

// PowerState
#define POWER_STATE_OFF 0
#define POWER_STATE_ON 1
#define POWER_STATE_SLEEP 2
int targetPowerState = 0;
unsigned long powerOffDebounceTime = 0;

// Other states
boolean ps_on = false; // Output state
boolean pwr_good = false; // Input state
boolean mb_pwr_led = false; // Input state
boolean mb_pwr_btn = false; // Output state

// Button debouncing
#define DEBOUNCE_DELAY 5

boolean src_pwr_btn_current_state = false;
boolean src_pwr_btn_last_state = false;
boolean src_pwr_btn_state = false;
unsigned long src_pwr_btn_debounce_time = 0;

boolean src_rst_btn_current_state = false;
boolean src_rst_btn_last_state = false;
boolean src_rst_btn_state = false;
int src_rst_btn_debounce_time = 0;


/* -- STATES -- */
int current_state = 0;
boolean startup_led_off_seen = false;

/* -- HELPERS -- */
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

void updateButtons() {
  // Power button
  src_pwr_btn_current_state = digitalRead(SRC_PWR_BTN);
  if (src_pwr_btn_current_state != src_pwr_btn_last_state) {
    src_pwr_btn_debounce_time = millis();
    src_pwr_btn_last_state = src_pwr_btn_current_state;
  }

  if ((millis() - src_pwr_btn_debounce_time) > DEBOUNCE_DELAY) {
    src_pwr_btn_state = src_pwr_btn_current_state;
  }

  // Reset button
  src_rst_btn_current_state = digitalRead(SRC_RST_BTN);
  if (src_rst_btn_current_state != src_rst_btn_last_state) {
    src_rst_btn_debounce_time = millis();
    src_rst_btn_last_state = src_rst_btn_current_state;
  }

  if ((millis() - src_rst_btn_debounce_time) > DEBOUNCE_DELAY) {
    src_rst_btn_state = src_rst_btn_current_state;
  }
}

void updateInputSignals() {
  pwr_good = digitalRead(PWR_GOOD_PIN);
  mb_pwr_led = (digitalRead(MB_PWR_LED) == LOW); // hehe active low
}

void updateOutputSignals() {
  // Control signals
  setShortPinState(ps_on, PS_ON_PIN);
  setShortPinState(mb_pwr_btn, MB_PWR_BTN);
  setShortPinState(src_rst_btn_state, MB_RST_BTN);

  // Diagnostic LEDs
  digitalWrite(LED_0, targetPowerState > 0);
  digitalWrite(LED_1, mb_pwr_btn);
  digitalWrite(LED_2, ps_on);
  digitalWrite(LED_3, pwr_good);
  digitalWrite(LED_4, mb_pwr_led);
}

void stateTransitions() {
  switch(current_state) {
    case 0:
      // Initial state (all off)
      // If power button is pressed, turn on PSU and move to next state
      // We are now turning on, so set target power state
      if (src_pwr_btn_state) {
        ps_on = true;
        targetPowerState = POWER_STATE_ON;
        startup_led_off_seen = false;
        current_state = 1;
      }
    break;

    case 1:
      // PSU is on, waiting for good power
      // When power becomes good, press motherboard power button
      if (pwr_good) {
        mb_pwr_btn = true;
      }

      // Ignore a stale on indication until the LED has first gone off
      if (!mb_pwr_led) {
        startup_led_off_seen = true;
      }

      // Wait for the motherboard LED to turn back on before releasing the power button
      if (pwr_good && startup_led_off_seen && mb_pwr_led) {
        mb_pwr_btn = false;
        current_state = 2;
      }
    break;

    case 2:
      // PC is on

      // Power button passes through
      mb_pwr_btn = src_pwr_btn_state;

      // TODO: Turn off MB if power good goes out
      // If motherboard LED turns off, move to next state
      if (!mb_pwr_led) {
        current_state = 3;
        powerOffDebounceTime = millis();
        targetPowerState = POWER_STATE_OFF;
      }
    break;

    case 3:
      // Waiting for PC to shut off

      // Power button continues to pass through
      mb_pwr_btn = src_pwr_btn_state;

      // Allow the motherboard LED to recover before shutting down the PSU
      {
        const unsigned long shutdownElapsed = millis() - powerOffDebounceTime;
        if (mb_pwr_led && shutdownElapsed <= PSU_SHUTDOWN_WAIT) {
          current_state = 2;
          targetPowerState = POWER_STATE_ON;
        } else if (shutdownElapsed > PSU_SHUTDOWN_WAIT) {
          ps_on = false;
          // Then wait for power good to go off
          if (!pwr_good) {
            current_state = 0;
          }
        }
      }
    break;
  }
}


/* -- MAINS -- */
void setup()
{
  // Short-pins (set as output, write low)
  setShortPinState(false, PS_ON_PIN);
  setShortPinState(false, MB_PWR_BTN);
  setShortPinState(false, MB_RST_BTN);

  // Normal inputs
  pinMode(PWR_GOOD_PIN, INPUT);
  pinMode(SRC_PWR_BTN, INPUT);
  pinMode(SRC_RST_BTN, INPUT);

  // Pullup inputs
  pinMode(MB_PWR_LED, INPUT_PULLUP);

  // Normal outputs
  pinMode(LED_0, OUTPUT);
  pinMode(LED_1, OUTPUT);
  pinMode(LED_2, OUTPUT);
  pinMode(LED_3, OUTPUT);
  pinMode(LED_4, OUTPUT);
}

void loop()
{
  // Debounce buttons
  updateButtons();

  // Update input signals
  updateInputSignals();

  // Handle state transitions
  stateTransitions();

  // Output
  updateOutputSignals();
}