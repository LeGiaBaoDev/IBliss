#include <Arduino.h>
#include "config.h"
#include "input.h"

static const int PINS[] = { BTN_BACK, BTN_HOME, BTN_SELECT, BTN_PREV, BTN_NEXT, ENC_SW };
static volatile int encSteps = 0;
static volatile bool pressed[6];
static volatile uint32_t lastPress[6];
static volatile uint32_t lastEnc = 0;
static volatile uint32_t firstAt = 0;

static void IRAM_ATTR onEncoder() {
  uint32_t now = micros();
  if (now - lastEnc < 2000) return;
  lastEnc = now;
  if (!firstAt) firstAt = millis();
  if (digitalRead(ENC_DT)) encSteps = encSteps + 1;
  else encSteps = encSteps - 1;
}

static void IRAM_ATTR onButton(void* arg) {
  int i = (int)(intptr_t)arg;
  uint32_t now = millis();
  if (now - lastPress[i] < 200) return;
  lastPress[i] = now;
  pressed[i] = true;
  if (!firstAt) firstAt = now;
}

void inputBegin() {
  pinMode(ENC_CLK, INPUT_PULLUP);
  pinMode(ENC_DT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ENC_CLK), onEncoder, FALLING);
  for (int i = 0; i < 6; i++) {
    pinMode(PINS[i], INPUT_PULLUP);
    attachInterruptArg(digitalPinToInterrupt(PINS[i]), onButton, (void*)(intptr_t)i, FALLING);
  }
}

Input inputRead() {
  bool p[6];
  noInterrupts();
  int steps = encSteps;
  encSteps = 0;
  for (int i = 0; i < 6; i++) { p[i] = pressed[i]; pressed[i] = false; }
  uint32_t at = firstAt;
  firstAt = 0;
  interrupts();
  if (p[3]) steps--;
  if (p[4]) steps++;
  return { steps, p[0], p[1], p[2] || p[5], at };
}
