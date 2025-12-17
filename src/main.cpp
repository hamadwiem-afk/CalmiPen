#include <Arduino.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_NeoPixel.h>
#include <Wire.h>

#define BUTTON_PIN 2
#define RGB_RED_PIN 9
#define RGB_GREEN_PIN 10
#define RGB_BLUE_PIN 11
#define NEOPIXEL_PIN 6
#define NUM_PIXELS 20

// Paramètres identiques pour bouton et mouvement
#define SCORE_MAX 100
#define INCREMENT 6
#define DECREMENT 2
#define THRESHOLD 1.8

Adafruit_MPU6050 mpu;
Adafruit_NeoPixel strip(NUM_PIXELS, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

// Scores
int buttonScore = 0;
int motionScore = 0;

unsigned long lastButtonActivity = 0;
unsigned long lastPress = 0;

float smoothMotion = 0;

// ===================================================================
// COULEURS LED STICK
// ===================================================================
uint32_t getColor(int level)
{
  if (level <= 0)
    return strip.Color(0, 0, 0);
  if (level < 4)
    return strip.Color(0, 255, 0); // Vert
  if (level < 7)
    return strip.Color(255, 255, 0); // Jaune
  return strip.Color(255, 0, 0);     // Rouge
}

void showLevel(int start, int count, int score)
{
  int level = map(score, 0, SCORE_MAX, 0, 10);
  int ledsOn = map(level, 0, 10, 0, count);
  uint32_t color = getColor(level);

  for (int i = 0; i < count; i++)
    strip.setPixelColor(start + i, (i < ledsOn) ? color : 0);
}

// ===================================================================
// ANIMATION “RESPIRATION VERTE” (niveau élevé mais pas max)
// ===================================================================
void calmingLight()
{
  static int b = 0, dir = 1;
  b += dir * 3;
  if (b >= 255)
    dir = -1;
  if (b <= 0)
    dir = 1;

  analogWrite(RGB_RED_PIN, 0);
  analogWrite(RGB_GREEN_PIN, b);
  analogWrite(RGB_BLUE_PIN, b);
}

// ===================================================================
// ANIMATION “MAX LEVEL” : vague bleue/turquoise relaxante
// ===================================================================
void calmingLightMax()
{
  static int t = 0;
  t++;

  int wave = (sin(t * 0.05) + 1) * 127; // 0 → 254

  int r = 0;
  int g = wave / 2; // turquoise doux
  int b = wave;     // bleu profond

  analogWrite(RGB_RED_PIN, r);
  analogWrite(RGB_GREEN_PIN, g);
  analogWrite(RGB_BLUE_PIN, b);
}

// ===================================================================
// SETUP
// ===================================================================
void setup()
{
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(RGB_RED_PIN, OUTPUT);
  pinMode(RGB_GREEN_PIN, OUTPUT);
  pinMode(RGB_BLUE_PIN, OUTPUT);

  strip.begin();
  strip.setBrightness(150);
  strip.show();

  if (!mpu.begin())
  {
    Serial.println("MPU6050 non détecté !");
    while (1)
      ;
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
}

// ===================================================================
// LOOP
// ===================================================================
void loop()
{
  unsigned long now = millis();

  // === BOUTON ======================================================
  if (digitalRead(BUTTON_PIN) == LOW && now - lastPress > 180)
  {
    buttonScore += INCREMENT;
    lastPress = now;
    lastButtonActivity = now;
  }

  if (now - lastButtonActivity > 500)
  {
    if (buttonScore > 0)
      buttonScore -= DECREMENT;
  }

  buttonScore = constrain(buttonScore, 0, SCORE_MAX);

  // === MOUVEMENT ===================================================
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  float accel = sqrt(a.acceleration.x * a.acceleration.x +
                     a.acceleration.y * a.acceleration.y +
                     a.acceleration.z * a.acceleration.z) -
                9.81;

  accel = abs(accel);
  smoothMotion = 0.9 * smoothMotion + 0.1 * accel;

  if (smoothMotion > THRESHOLD)
    motionScore += INCREMENT;
  else if (motionScore > 0)
    motionScore -= DECREMENT;

  motionScore = constrain(motionScore, 0, SCORE_MAX);

  // === LED STICK ===================================================
  strip.clear();

  showLevel(0, 10, buttonScore);
  showLevel(10, 10, motionScore);

  strip.show();
  // ================== CLIGNOTEMENT MAX STRESS ==================
  if (buttonScore >= SCORE_MAX || motionScore >= SCORE_MAX)
  {

    unsigned long startBlink = millis();

    while (millis() - startBlink < 5000)
    { // Pendant 5 secondes

      // Rouge ON
      for (int i = 0; i < NUM_PIXELS; i++)
        strip.setPixelColor(i, strip.Color(255, 0, 0));
      strip.show();
      delay(150);

      // Rouge OFF
      for (int i = 0; i < NUM_PIXELS; i++)
        strip.setPixelColor(i, strip.Color(0, 0, 0));
      strip.show();
      delay(150);
    }

    // Quand les 5 sec sont passées → on remet le stick tout en vert
    for (int i = 0; i < NUM_PIXELS; i++)
      strip.setPixelColor(i, strip.Color(0, 255, 0));
    strip.show();

    // Reset des scores pour repartir calmement
    buttonScore = 0;
    motionScore = 0;
  }

  // === LED RGB (stylo émotionnel) =================================
  int maxLevel = max(buttonScore, motionScore);
  int level = map(maxLevel, 0, SCORE_MAX, 0, 10);

  if (level >= 10)
  {
    calmingLightMax(); // Animation max
  }
  else if (level >= 7)
  {
    calmingLight(); // Animation respiration verte
  }
  else if (level >= 4)
  {
    analogWrite(RGB_RED_PIN, 255);
    analogWrite(RGB_GREEN_PIN, 180);
    analogWrite(RGB_BLUE_PIN, 0);
  }
  else
  {
    analogWrite(RGB_RED_PIN, 0);
    analogWrite(RGB_GREEN_PIN, 255);
    analogWrite(RGB_BLUE_PIN, 0);
  }

  // Debug
  Serial.print("BtnScore=");
  Serial.print(buttonScore);
  Serial.print(" | MotScore=");
  Serial.print(motionScore);
  Serial.print(" | Level=");
  Serial.println(level);

  delay(30);
}
