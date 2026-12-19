/**
 * KubicPowerControl
 *
 * Power controller for an industrial motherboard-based PC that doesn't have a 24-pin connector
 * 
 * Radded
 */

// Reset function so the arduino can reboot itself
void(* resetFunc) (void) = 0;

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
#define SRC_PWR_BTN 7 // Active-low button with internal pullup
#define SRC_RST_BTN 8 // Active-low button with internal pullup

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
boolean mb_pwr_good_set = false;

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
  src_pwr_btn_current_state = (digitalRead(SRC_PWR_BTN) == LOW);
  if (src_pwr_btn_current_state != src_pwr_btn_last_state) {
    src_pwr_btn_debounce_time = millis();
    src_pwr_btn_last_state = src_pwr_btn_current_state;
  }

  if ((millis() - src_pwr_btn_debounce_time) > DEBOUNCE_DELAY) {
    if (src_pwr_btn_current_state != src_pwr_btn_state) {
      Serial.print("PWR BTN ");
      if (src_pwr_btn_current_state) Serial.println("PRESS");
      else Serial.println("RELEASE");
    }
    src_pwr_btn_state = src_pwr_btn_current_state;
  }

  // Reset button
  src_rst_btn_current_state = (digitalRead(SRC_RST_BTN) == LOW);
  if (src_rst_btn_current_state != src_rst_btn_last_state) {
    src_rst_btn_debounce_time = millis();
    src_rst_btn_last_state = src_rst_btn_current_state;
  }

  if ((millis() - src_rst_btn_debounce_time) > DEBOUNCE_DELAY) {
    if (src_rst_btn_current_state != src_rst_btn_state) {
      Serial.print("RST BTN ");
      if (src_rst_btn_current_state) Serial.println("PRESS");
      else Serial.println("RELEASE");
    }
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

  // Set Arduino's internal LED to match desired power state
  digitalWrite(LED_BUILTIN, targetPowerState > 0);
}

void stateTransitions() {
  switch(current_state) {
    case 0:
      // Initial state (all off)
      // If power button is pressed, turn on PSU and move to next state
      // We are now turning on, so set target power state
      if (src_pwr_btn_state) {
        Serial.println("0 -> 1: Turning PSU on");
        ps_on = true;
        targetPowerState = POWER_STATE_ON;
        startup_led_off_seen = false;
        current_state = 1;
      }
    break;

    case 1:
      // PSU is on, waiting for good power
      // When power becomes good, press motherboard power button
      if (pwr_good && !mb_pwr_good_set) {
        Serial.println("1: Power is now good! Turning on motherboard");
        mb_pwr_btn = true;
        mb_pwr_good_set = true;
      }

      // Ignore a stale on indication until the LED has first gone off
      if (!mb_pwr_led && !startup_led_off_seen) {
        Serial.println("1: Stale-on cleared");
        startup_led_off_seen = true;
      }

      // Wait for the motherboard LED to turn back on before releasing the power button
      if (pwr_good && startup_led_off_seen && mb_pwr_led) {
        Serial.println("1 -> 2: MB is on, releasing power button");
        mb_pwr_btn = false;
        mb_pwr_good_set = false;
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
        Serial.println("2 -> 3: MB is off");
        current_state = 3;
        powerOffDebounceTime = millis();
        targetPowerState = POWER_STATE_OFF;
      }
    break;

    case 3:
      // Waiting for PC to shut off

      // Power button continues to pass through
      mb_pwr_btn = src_pwr_btn_state;

      // Wait for an elapsed time.
      // If motherboard comes back on, go to state 2
      // If motherboard remains off, turn off PSU
      const unsigned long shutdownElapsed = millis() - powerOffDebounceTime;
      if (mb_pwr_led && shutdownElapsed <= PSU_SHUTDOWN_WAIT) {
        Serial.println("3 -> 2: MB came back on");
        current_state = 2;
        targetPowerState = POWER_STATE_ON;
      } else if (shutdownElapsed > PSU_SHUTDOWN_WAIT) {
        if (!mb_pwr_good_set) Serial.println("3 -> 0: MB did not come back on in time, turning off PSU");
        mb_pwr_good_set = true;
        ps_on = false;
        // Then wait for power good to go off
        if (!pwr_good) {
          Serial.println("3 -> 2: Power good cleared");
          mb_pwr_good_set = false;
          current_state = 0;
        }
      }
    break;
  }
}


/* -- MAINS -- */
void setup()
{
  // Initialize Serial
  Serial.begin(9600);
  Serial.println("INIT minikubic power control");

  // Short-pins (set as output, write low)
  setShortPinState(false, PS_ON_PIN);
  setShortPinState(false, MB_PWR_BTN);
  setShortPinState(false, MB_RST_BTN);

  // Normal inputs
  pinMode(PWR_GOOD_PIN, INPUT);

  // Pullup inputs
  pinMode(MB_PWR_LED, INPUT_PULLUP);
  pinMode(SRC_PWR_BTN, INPUT_PULLUP);
  pinMode(SRC_RST_BTN, INPUT_PULLUP);

  // Built-in power-state LED
  pinMode(LED_BUILTIN, OUTPUT);

  Serial.println("Ready");
}

void loop()
{
  // Debounce buttons
  updateButtons();

  // If both buttons are pressed at the same time, force reboot
  if (src_pwr_btn_state == true && src_rst_btn_state == true) {
    Serial.println("HARD RESET NOW");
    delay(100);
    resetFunc();
  }

  // Update input signals
  updateInputSignals();

  // Handle state transitions
  stateTransitions();

  // Output
  updateOutputSignals();
}