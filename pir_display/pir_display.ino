#include <TFT_HX8357.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

TFT_HX8357 tft = TFT_HX8357();
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

// Servo pulse range (adjust per your servos)
#define SERVO_MIN 150   // ~0 degrees
#define SERVO_MAX 600   // ~180 degrees

#define NUM_SERVOS 3

// Animation keyframes: angles for each servo
const int NUM_FRAMES = 6;
const int animation[NUM_FRAMES][NUM_SERVOS] = {
  // CH0    CH1    CH2
  {  20,    90,   150 },
  { 120,    50,    90 },
  {  20,   130,    30 },
  { 120,    90,   150 },
  {  60,    30,    90 },
  { 120,   130,    30 },
};

#define FRAME_DELAY 400

int currentFrame = 0;
unsigned long lastFrameTime = 0;

int angleToPulse(int angle) {
  return map(angle, 0, 180, SERVO_MIN, SERVO_MAX);
}

void setup() {
  Serial.begin(9600);

  // Init display
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(3);
  tft.setCursor(60, 20);
  tft.print("Animatronic Pizza");

  tft.setTextColor(TFT_YELLOW);
  tft.setTextSize(4);
  tft.setCursor(100, 140);
  tft.print("DEMO MODE");

  // Init PCA9685
  pwm.begin();
  pwm.setPWMFreq(50);
  delay(10);

  Serial.println("Demo running");
}

void loop() {
  if (millis() - lastFrameTime >= FRAME_DELAY) {
    currentFrame = (currentFrame + 1) % NUM_FRAMES;
    for (int i = 0; i < NUM_SERVOS; i++) {
      pwm.setPWM(i, 0, angleToPulse(animation[currentFrame][i]));
    }
    Serial.print("Frame: ");
    Serial.println(currentFrame);
    lastFrameTime = millis();
  }

  delay(50);
}
