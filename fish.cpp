// 28BYJ-48 Stepper Motor with LED Matrix Display
// Wire colors: Red=5V, Orange=IN1, Yellow=IN2, Pink=IN3, Blue=IN4

#include "Arduino_LED_Matrix.h"

ArduinoLEDMatrix matrix;
int motorPins[] = { 8, 9, 10, 11 };  // IN1, IN2, IN3, IN4

unsigned long feedingInterval = 12UL * 60 * 60 * 1000;  // 12 hours in milliseconds
unsigned long countdownTimer = 0;                       // Start at 0 to trigger immediate feeding
unsigned long lastUpdate = 0;

// LED pulsing variables
const int LED_PIN = LED_BUILTIN;
float ledBrightness = 0;
float ledDirection = 1;
unsigned long lastLedUpdate = 0;

const int stepSequence[8][4] = {
  { 1, 0, 0, 0 },
  { 1, 1, 0, 0 },
  { 0, 1, 0, 0 },
  { 0, 1, 1, 0 },
  { 0, 0, 1, 0 },
  { 0, 0, 1, 1 },
  { 0, 0, 0, 1 },
  { 1, 0, 0, 1 }
};

// Shared digit patterns for LED display (3x5 pixels each)
const byte digits[10][5][3] = {
  // 0
  { { 1, 1, 1 }, { 1, 0, 1 }, { 1, 0, 1 }, { 1, 0, 1 }, { 1, 1, 1 } },
  // 1
  { { 0, 1, 0 }, { 1, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 }, { 1, 1, 1 } },
  // 2
  { { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 }, { 1, 0, 0 }, { 1, 1, 1 } },
  // 3
  { { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 } },
  // 4
  { { 1, 0, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 0, 1 }, { 0, 0, 1 } },
  // 5
  { { 1, 1, 1 }, { 1, 0, 0 }, { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 } },
  // 6
  { { 1, 1, 1 }, { 1, 0, 0 }, { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 } },
  // 7
  { { 1, 1, 1 }, { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, 1 } },
  // 8
  { { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 } },
  // 9
  { { 1, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 0, 1 }, { 1, 1, 1 } }
};

// Letter patterns for display
const byte letterH[5][3] = {
  { 1, 0, 1 },
  { 1, 0, 1 },
  { 1, 1, 1 },
  { 1, 0, 1 },
  { 1, 0, 1 }
};

const byte letterM[5][3] = {
  { 1, 0, 1 },
  { 1, 1, 1 },
  { 1, 1, 1 },
  { 1, 0, 1 },
  { 1, 0, 1 }
};

const byte letterS[5][3] = {
  { 1, 1, 1 },
  { 1, 0, 0 },
  { 1, 1, 1 },
  { 0, 0, 1 },
  { 1, 1, 1 }
};

// Fish graphic for feeding display
const byte fishFrame[8][12] = {
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0 },
  { 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 },
  { 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1 },
  { 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
  { 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 },
  { 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
};

void setup() {
  // Set motor pins as outputs
  for (int i = 0; i < 4; i++) {
    pinMode(motorPins[i], OUTPUT);
  }
  Serial.begin(9600);
  Serial.println("Fish Feeder Starting...");

  // Initialize LED matrix
  matrix.begin();

  // Initialize built-in LED for pulsing
  pinMode(LED_PIN, OUTPUT);

  // Start with lastUpdate = 0 so feeding runs immediately
  lastUpdate = 0;
}

void setStep(int step) {
  for (int i = 0; i < 4; i++) {
    digitalWrite(motorPins[i], stepSequence[step][i]);
  }
}

void off() {
  for (int i = 0; i < 4; i++) {
    digitalWrite(motorPins[i], 0);
  }
}

void displayTime(int value, const byte (*letter)[3]) {
  matrix.clear();

  byte frame[8][12];
  memset(frame, 0, sizeof(frame));

  int digit1 = value / 10;
  int digit2 = value % 10;

  // Draw digits with spacing: cols 0-2, 4-6, 8-10
  for (int row = 0; row < 5; row++) {
    for (int col = 0; col < 3; col++) {
      frame[row + 1][col] = digits[digit1][row][col];      // Tens digit (cols 0-2)
      frame[row + 1][col + 4] = digits[digit2][row][col];  // Units digit (cols 4-6)
      frame[row + 1][col + 8] = letter[row][col];          // Letter (cols 8-10)
    }
  }

  matrix.renderBitmap(frame, 8, 12);
}

void displayFish() {
  matrix.clear();
  matrix.renderBitmap(fishFrame, 8, 12);
}

void updateBreathingLED() {
  unsigned long currentMillis = millis();

  // Update LED every 10ms for smooth breathing effect
  if (currentMillis - lastLedUpdate >= 10) {
    lastLedUpdate = currentMillis;

    // Breathing pattern: complete cycle in ~2 seconds (1 second up, 1 second down)
    ledBrightness += ledDirection * 2.5;  // Adjust speed of breathing

    if (ledBrightness >= 255) {
      ledBrightness = 255;
      ledDirection = -1;  // Start dimming
    } else if (ledBrightness <= 0) {
      ledBrightness = 0;
      ledDirection = 1;  // Start brightening
    }

    analogWrite(LED_PIN, (int)ledBrightness);
  }
}

void loop() {
  unsigned long currentMillis = millis();

  // Update breathing LED continuously
  updateBreathingLED();

  // Update countdown timer
  if (currentMillis - lastUpdate >= 1000) {  // Update every second
    if (countdownTimer > 1000) {
      countdownTimer -= 1000;
    } else {
      countdownTimer = 0;
    }
    lastUpdate = currentMillis;

    // Display countdown
    unsigned long totalSeconds = countdownTimer / 1000;

    if (totalSeconds >= 3600) {  // >= 1 hour, show hours
      int hours = totalSeconds / 3600;
      displayTime(hours, letterH);
    } else if (totalSeconds >= 60) {  // >= 1 minute, show minutes
      int minutes = totalSeconds / 60;
      displayTime(minutes, letterM);
    } else {  // < 1 minute, show seconds
      displayTime((int)totalSeconds, letterS);
    }
  }

  // Check if it's time to feed
  if (countdownTimer == 0) {
    Serial.println("Feeding time!");

    // Show fish at start of feeding
    displayFish();

    // Rotate counter-clockwise
    Serial.println("Counter-clockwise");
    for (int i = 0; i < 512; i++) {  // ~1 full rotation
      for (int step = 7; step >= 0; step--) {
        setStep(step);
        delay(2);
      }
    }
    off();

    // Clear display at end of feeding
    matrix.clear();

    // Reset countdown for next feeding
    countdownTimer = feedingInterval;
    Serial.println("Next feeding in 12 hours");
  }
}
