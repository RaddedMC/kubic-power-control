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
#define PS_ON_PIN 2



void setup()
{
  // initialize LED digital pin as an output.
  pinMode(LED_BUILTIN, OUTPUT);
  // initialize PSU on signal as output
  pinMode(PS_ON_PIN, OUTPUT);
}

void loop()
{
  // turn the LED on (HIGH is the voltage level)
  digitalWrite(LED_BUILTIN, HIGH);
  // turn the power supply on
  digitalWrite(PS_ON_PIN, LOW);
  pinMode(PS_ON_PIN, OUTPUT);

  // wait for a second
  delay(5000);

  // turn the LED off by making the voltage LOW
  digitalWrite(LED_BUILTIN, LOW);
  // Turn the power supply off
  pinMode(PS_ON_PIN, INPUT);

   // wait for a second
  delay(5000);
}