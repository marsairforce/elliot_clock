#include "hardware.h"

// Since we just sleep between moving the motor, this allows for fine adjustments if needed.
#define ADJ 0UL

// For 4096 steps/rev (1:64 gear reduction, and 64 half steps per revolution)
// For a clock to make it move one full revolution every 60 seconds, we need to make 4096 steps in 60 seconds, which is 68.2667 steps per second.
// we need about 2ms

const int MOTOR_DELAY = 4; // in milliseconds
constexpr unsigned long PAUSE_US = (60UL * 1000UL * 1000UL) / 4096UL + ADJ;

constexpr unsigned long FAST_PAUSE_US = 2000UL;

volatile bool buttonPressed = false;
uint8_t currentLedState = 0x00;
unsigned long lastFastStepTimeUs = 0;

// Tracking Time via Motor Steps
// 4096 steps per minute = ~68.2667 steps per second
constexpr float STEPS_PER_SECOND = 4096.0f / 60.0f;

uint32_t bootUnixTime = 0;    // Timestamp when the clock started up
int32_t targetStepCount = 0;  // How many steps the motor *should* have taken
int32_t currentStepCount = 0; // How many steps the motor has actually taken

// Tracker to prevent the hourly chime from firing repeatedly during that 1-second window
int lastChimedHour = -1;

void buttonISR()
{
  buttonPressed = true;
}

void setup()
{
  buzzer.begin();
  shiftReg.begin();
  clockMotor.begin();

  // Initialize I2C and the DS1307 RTC Breakout
  if (!rtc.begin())
  {
    buzzer.errorSound();
  }

  DateTime now = rtc.now();
  bootUnixTime = now.unixtime();
  currentStepCount = 0;

  attachInterrupt(digitalPinToInterrupt(PIN_SW_IN), buttonISR, RISING);
  shiftReg.primeMatrix(currentLedState);

  lastFastStepTimeUs = micros();
}

void loop()
{
  unsigned long currentMicros = micros();
  DateTime now = rtc.now();

  // ==========================================
  // 1. HOURLY CHIME TRIGGER (NEW)
  // ==========================================
  // Triggers exactly on the hour mark (e.g., xx:00:00)
  if (now.minute() == 0 && now.second() == 0)
  {
    if (now.hour() != lastChimedHour)
    {

      // NIGHT MODE FILTER: Only chime between 8 AM and 9 PM (21:00) inclusive
      if (now.hour() >= 8 && now.hour() <= 21)
      {
        buzzer.playHourlyChime();
      }

      lastChimedHour = now.hour(); // Lock it out for the rest of this hour
    }
  }

  // ==========================================
  // 2. STANDARD TRACKING (CRUISE CONTROL IS OFF)
  // ==========================================
  if (!(currentLedState & (LED_1 | LED_2)))
  {
    uint32_t elapsedSeconds = now.unixtime() - bootUnixTime;

    // Calculate absolute intended positions
    targetStepCount = (int32_t)(elapsedSeconds * STEPS_PER_SECOND);

    // If the motor is lagging behind the RTC, step it to catch up!
    if (currentStepCount < targetStepCount)
    {
      clockMotor.step(-1); // Advance forward
      currentStepCount++;

      // ACOUSTIC CLOCK TICK/TOCK GENERATOR ---
      static uint32_t lastSoundSecond = 0;
      if (now.second() != lastSoundSecond)
      {
        // Alternate between "Tick" on even seconds and "Tock" on odd seconds
        if (now.second() % 2 == 0)
        {
          tone(PIN_BUZZER, 800, 3);
        }
        else
        {
          tone(PIN_BUZZER, 500, 3);
        }
        lastSoundSecond = now.second(); // Lock it out for the rest of this second
      }

      delay(4); // Brief spacing to allow coil saturation
    }
  }

  // ==========================================
  // 3. CRUISE CONTROL MODE (TIME ADJUSTMENT)
  // ==========================================
  else if (currentLedState & LED_1) // Rapid Reverse
  {
    if (currentMicros - lastFastStepTimeUs >= FAST_PAUSE_US)
    {
      lastFastStepTimeUs += FAST_PAUSE_US;
      clockMotor.step(1);

      // Re-zero the sync baseline on manual adjustment
      DateTime now = rtc.now();
      bootUnixTime = now.unixtime();
      currentStepCount = 0;
    }
  }
  else if (currentLedState & LED_2) // Rapid Forward
  {
    if (currentMicros - lastFastStepTimeUs >= FAST_PAUSE_US)
    {
      lastFastStepTimeUs += FAST_PAUSE_US;
      clockMotor.step(-1);

      DateTime now = rtc.now();
      bootUnixTime = now.unixtime();
      currentStepCount = 0;
    }
  }

  // ==========================================
  // 4. UI AND INTERRUPT MANAGEMENT
  // ==========================================
  if (buttonPressed)
  {
    uint8_t btn = shiftReg.scanButtons(currentLedState);

    if (btn != 0)
    {
      buzzer.clickSound();

      if (btn == shiftReg.SW_1)
      {
        // Toggle stateful fast forward mode
        currentLedState ^= LED_1;
        // Mutually exclusive: turn off reverse if forward is activated
        currentLedState &= ~LED_2;

        // Clear the hold-loop logic entirely to prevent trapping the code
        shiftReg.waitForRelease(currentLedState);
        lastFastStepTimeUs = micros();
      }
      else if (btn == shiftReg.SW_2)
      {
        // Toggle stateful fast reverse mode
        currentLedState ^= LED_2;
        // Mutually exclusive: turn off forward if reverse is activated
        currentLedState &= ~LED_1;

        shiftReg.waitForRelease(currentLedState);
        lastFastStepTimeUs = micros();
      }
      else if (btn == shiftReg.SW_3)
      {
        // Emergency stop or kill all adjustments
        currentLedState &= ~(LED_1 | LED_2);
        shiftReg.waitForRelease(currentLedState);

        // Exiting adjustment mode: Lock current hand placement as the new reference
        DateTime now = rtc.now();
        bootUnixTime = now.unixtime();
        currentStepCount = 0;
      }
    }

    shiftReg.primeMatrix(currentLedState);
    buttonPressed = false;
  }
}