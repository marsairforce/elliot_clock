#include <Arduino.h>

// When we are using Micro:Bit
#if defined(ARDUINO_MICROBIT_V2) || defined(ARDUINO_BBC_MICROBIT_V2)
#define IN1 8
#define IN2 12
#define IN3 13
#define IN4 14

#define BUTTON_A PIN_BUTTON_A
#define BUTTON_B PIN_BUTTON_B

#define ADJ 160UL

#elif defined(ARDUINO_AVR_UNO)
#define IN1 7
#define IN2 8
#define IN3 9
#define IN4 10

#define BUTTON_A 5
#define BUTTON_B 6

#define ADJ 00UL

#endif

// For 4096 steps/rev (1:64 gear reduction, and 64 half steps per revolution)
// For a clock to make it move one full revolution every 60 seconds, we need to make 4096 steps in 60 seconds, which is 68.2667 steps per second.
// we need about 2ms

const int MOTOR_DELAY = 4; // in milliseconds
const unsigned long PAUSE_US = (60UL * 1000UL * 1000UL / 4096UL) + ADJ;
int stepSequenceIndex = 0;
const int STEP_DIR = -1; // v1 chassis needs +1, v1.1 chassis needs -1

// 8-step half-step pattern: 1, 1&2, 2, 2&3, 3, 3&4, 4, 4&1
// when dir = +1, the sequence is 0, 1, 2, 3, 4, 5, 6, 7
// when dir = -1, the sequence is 7, 6, 5, 4, 3, 2, 1, 0
void stepMotor(int dir, int motor_delay = MOTOR_DELAY)
{
  static int stepSequenceIndex = 0;

  if (dir > 0)
  {
    stepSequenceIndex = (stepSequenceIndex + 1) % 8;
  }
  else if (dir < 0)
  {
    stepSequenceIndex = (stepSequenceIndex - 1 + 8) % 8;
  }
  switch (stepSequenceIndex)
  {
  case 0: // 1
    digitalWrite(IN1, HIGH);
    delay(motor_delay);
    digitalWrite(IN1, LOW);
    break;
  case 1: // 1 & 2
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, HIGH);
    delay(motor_delay);
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);

    break;
  case 2: // 2
    digitalWrite(IN2, HIGH);
    delay(motor_delay);
    digitalWrite(IN2, LOW);
    break;
  case 3: // 2 & 3
    digitalWrite(IN2, HIGH);
    digitalWrite(IN3, HIGH);
    delay(motor_delay);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);

    break;
  case 4: // 3
    digitalWrite(IN3, HIGH);
    delay(motor_delay);
    digitalWrite(IN3, LOW);
    break;
  case 5: // 3 & 4
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, HIGH);
    delay(motor_delay);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
    break;
  case 6: // 4
    digitalWrite(IN4, HIGH);
    delay(motor_delay);
    digitalWrite(IN4, LOW);
    break;
  case 7: // 4 & 1
    digitalWrite(IN1, HIGH);
    digitalWrite(IN4, HIGH);
    delay(motor_delay);
    digitalWrite(IN1, LOW);
    digitalWrite(IN4, LOW);
    break;
  default:
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
    break;
  }
}

void setup()
{
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  stepMotor(0);

  pinMode(BUTTON_A, INPUT_PULLUP);
  pinMode(BUTTON_B, INPUT_PULLUP);
}

void loop()
{
  static unsigned long lastStepTimeUs = micros();
  bool buttonAPressed = (digitalRead(BUTTON_A) == LOW);
  bool buttonBPressed = (digitalRead(BUTTON_B) == LOW);

  unsigned long currentMicros = micros();
  if (buttonBPressed)
  {
    stepMotor(STEP_DIR, 2);
  }
  else if (buttonAPressed)
  {
    stepMotor(-(STEP_DIR), 2);
  }
  else if (currentMicros - lastStepTimeUs >= PAUSE_US)
  {
    lastStepTimeUs = currentMicros;
    stepMotor(STEP_DIR);
  }
}
