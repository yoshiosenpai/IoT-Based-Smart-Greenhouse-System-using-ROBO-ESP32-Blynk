// IoT-Based Smart Greenhouse System using ROBO ESP32 + Blynk


#define BLYNK_TEMPLATE_ID "TMPL6cL4PCW7x"
#define BLYNK_TEMPLATE_NAME "Smart Green House"
#define BLYNK_AUTH_TOKEN "trMQvKIJoK662sh6CCY04pHK1CK7fJ52"

#include <WiFi.h>
#include <Wire.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>


// WiFi credentials
char ssid[] = "blynk";
char pass[] = "a123456??";

// DHT11 sensor (ROBO ESP32 Grove 1 -> GPIO17)
#define DHTPIN  17       // DHT11 data on Grove 1 signal pin (GPIO17)
#define DHTTYPE DHT11

// Soil moisture sensor (analog) on Grove 7 (GPIO36 / ADC1_0)
#define SOIL_PIN  36     // Analog input from soil moisture sensor (Grove 7, GPIO36)

// Actuators – ROBO ESP32 built-in motor driver (no relay needed)
// Motor 2 = Fan:  M2A = D14, M2B = D27
// Motor 1 = Pump: M1A = D12, M1B = D13
#define FAN_PIN_A     14  // Motor 2, M2A
#define FAN_PIN_B     27  // Motor 2, M2B
#define PUMP_PIN_A    12  // Motor 1, M1A
#define PUMP_PIN_B    13  // Motor 1, M1B

// ROBO ESP32 on-board NeoPixel (2 LEDs) on D15
#define NEOPIXEL_PIN   15
#define NEOPIXEL_COUNT 2
#define NEOPIXEL_BRIGHTNESS 40  // 0–255 (keep low to save power)
// Set to 1 if you want NeoPixels ON by default even if Blynk V20 was never set yet
#define NEOPIXEL_DEFAULT_ON 1

// Control thresholds (tune these for your plants)
float TEMP_MAX = 30.0;      // °C – turn fan ON above this
float HUM_MIN  = 50.0;      // %  – optional, not used directly here
int   SOIL_DRY_THRESHOLD = 2500; // ADC value – above this = soil DRY → pump ON (raise this if pump runs too often)

// Pump speed: 0–255. Lower = slower. 255 = full speed. Try 80–150 for gentler watering.
#define PUMP_SPEED  120

// Blynk virtual pins
#define VPIN_TEMP      V0
#define VPIN_HUM       V1
#define VPIN_SOIL      V2
#define VPIN_FAN_STATE V4
#define VPIN_PUMP_STATE V5
#define VPIN_LIGHT_STATE V6

// Optional manual override buttons in Blynk
#define VPIN_FAN_MANUAL   V10
#define VPIN_PUMP_MANUAL  V11
#define VPIN_LIGHT_MANUAL V12

// NeoPixel on/off control in Blynk (add a Switch widget)
#define VPIN_NEOPIXEL_ENABLE V20

// OLED display – Grove 2 (I2C: SDA=D21, SCL=D22)
#define OLED_SDA       21
#define OLED_SCL       22
#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire);
bool oledFound = false;


DHT dht(DHTPIN, DHTTYPE);
Adafruit_NeoPixel pixels(NEOPIXEL_COUNT, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

// Manual override flags (false = automatic mode)
bool fanManual   = false;
bool pumpManual  = false;
bool lightManual = false;

// Manual override states
bool fanManualState   = false;
bool pumpManualState  = false;
bool lightManualState = false;

// Track last states for NeoPixel indicator
bool lastFanOn = false;
bool lastPumpOn = false;
bool lastLightOn = false;
bool neopixelEnabled = (NEOPIXEL_DEFAULT_ON == 1);

// PWM for pump speed (Motor 1: D12, D13). ESP32 Arduino 3.x uses ledcAttach(pin, freq, resolution).
#define PUMP_LEDC_FREQ  20000
#define PUMP_LEDC_RES   8

// NeoPixel: only ON/OFF from Blynk (V20). When ON = warm white; when OFF = off.
void setPixels() {
  if (!neopixelEnabled) {
    pixels.clear();
    pixels.show();
    return;
  }
  uint32_t c = pixels.Color(255, 180, 80);  // warm white when ON
  for (int i = 0; i < NEOPIXEL_COUNT; i++) {
    pixels.setPixelColor(i, c);
  }
  pixels.show();
}

void neopixelSelfTest() {
  // Quick startup test (similar to Cytron tutorial): RED -> GREEN -> BLUE -> OFF
  uint32_t colors[] = {
    pixels.Color(255, 0, 0),
    pixels.Color(0, 255, 0),
    pixels.Color(0, 0, 255),
    pixels.Color(0, 0, 0),
  };

  for (int ci = 0; ci < 4; ci++) {
    for (int i = 0; i < NEOPIXEL_COUNT; i++) {
      pixels.setPixelColor(i, colors[ci]);
    }
    pixels.show();
    delay(250);
  }
}

// Blynk: NeoPixel ON/OFF only (V20). Add one Switch widget on V20: 0 = OFF, 1 = ON
BLYNK_WRITE(VPIN_NEOPIXEL_ENABLE) {
  int value = param.asInt(); // 0 = OFF, 1 = ON
  neopixelEnabled = (value == 1);
  setPixels();
  Blynk.virtualWrite(VPIN_LIGHT_STATE, value);  // keep V6 in sync so dashboard shows state
}

// Helper: drive motor (A/B = ROBO ESP32 MxA/MxB). Forward = A HIGH, B LOW; Off = brake (both LOW)
void setFan(bool on) {
  if (on) {
    digitalWrite(FAN_PIN_A, HIGH);
    digitalWrite(FAN_PIN_B, LOW);
  } else {
    digitalWrite(FAN_PIN_A, LOW);
    digitalWrite(FAN_PIN_B, LOW);  // brake
  }
  Blynk.virtualWrite(VPIN_FAN_STATE, on ? 1 : 0);
  lastFanOn = on;
  setPixels();
}

// Pump: your wiring positive→M1B (D13), negative→M1A (D12). So run with M1B PWM, M1A LOW.
void setPump(bool on) {
  if (on) {
    ledcWrite(PUMP_PIN_B, PUMP_SPEED);  // M1B (D13) = PWM
    ledcWrite(PUMP_PIN_A, 0);           // M1A (D12) = LOW
  } else {
    ledcWrite(PUMP_PIN_A, 0);
    ledcWrite(PUMP_PIN_B, 0);           // brake
  }
  Blynk.virtualWrite(VPIN_PUMP_STATE, on ? 1 : 0);
  lastPumpOn = on;
  setPixels();
}

// "Light" is now the on-board NeoPixel status (not a physical grow light on GPIO21)
void setGrowLight(bool on) {
  Blynk.virtualWrite(VPIN_LIGHT_STATE, on ? 1 : 0);
  lastLightOn = on;
  setPixels();
}

// When you toggle "Fan Switch" or "Pump State" in the dashboard (V4, V5), we apply it and switch to manual mode
BLYNK_WRITE(VPIN_FAN_STATE) {
  int value = param.asInt();  // 0 = OFF, 1 = ON
  fanManual = true;
  fanManualState = (value == 1);
  setFan(fanManualState);
}

BLYNK_WRITE(VPIN_PUMP_STATE) {
  int value = param.asInt();  // 0 = OFF, 1 = ON
  pumpManual = true;
  pumpManualState = (value == 1);
  setPump(pumpManualState);
}

// Optional: 3-way manual override (V10, V11, V12): 0 = Auto, 1 = Force ON, 2 = Force OFF
BLYNK_WRITE(VPIN_FAN_MANUAL) {
  int value = param.asInt();
  if (value == 0) {
    fanManual = false;
  } else {
    fanManual = true;
    fanManualState = (value == 1);
    setFan(fanManualState);
  }
}

BLYNK_WRITE(VPIN_PUMP_MANUAL) {
  int value = param.asInt();
  if (value == 0) {
    pumpManual = false;
  } else {
    pumpManual = true;
    pumpManualState = (value == 1);
    setPump(pumpManualState);
  }
}

BLYNK_WRITE(VPIN_LIGHT_MANUAL) {
  int value = param.asInt();
  if (value == 0) {
    lightManual = false;
  } else {
    lightManual = true;
    lightManualState = (value == 1);
    setGrowLight(lightManualState);
  }
}

// Periodic sensor reading and automatic control
BlynkTimer timer;

void readSensorsAndControl() {
  // Read DHT11
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("Failed to read from DHT11 sensor!");
  } else {
    Serial.print("Temp: ");
    Serial.print(t);
    Serial.print(" C  Humidity: ");
    Serial.print(h);
    Serial.println(" %");
    Blynk.virtualWrite(VPIN_TEMP, t);
    Blynk.virtualWrite(VPIN_HUM, h);
  }

  // Read soil moisture (analog)
  int soilRaw = analogRead(SOIL_PIN);
  Serial.print("Soil raw: ");
  Serial.println(soilRaw);
  Blynk.virtualWrite(VPIN_SOIL, soilRaw);

  // Automatic control logic (only when not in manual mode)

  // Fan control: if temperature is high
  if (!fanManual && !isnan(t)) {
    bool fanOn = (t >= TEMP_MAX);
    setFan(fanOn);
  }

  // Water pump control: if soil is dry
  if (!pumpManual) {
    bool pumpOn = (soilRaw >= SOIL_DRY_THRESHOLD);
    setPump(pumpOn);
  }

  // Grow light control is manual only (no LDR automatic control)


  updateOLED(t, h, soilRaw);
}

void updateOLED(float tempC, float hum, int soilRaw) {
  if (!oledFound) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("Smart Greenhouse"));
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);
  display.setCursor(0, 14);
  if (!isnan(tempC))
    display.printf("Temp:  %.1f C\n", tempC);
  else
    display.println(F("Temp:  --"));
  if (!isnan(hum))
    display.printf("Hum:   %.0f %%\n", hum);
  else
    display.println(F("Hum:   --"));
  display.printf("Soil:  %d\n", soilRaw);
  display.display();
}

// Sync handler: send initial states when device connects to Blynk
BLYNK_CONNECTED() {
  Blynk.syncVirtual(VPIN_FAN_MANUAL, VPIN_PUMP_MANUAL, VPIN_LIGHT_MANUAL, VPIN_NEOPIXEL_ENABLE);
}

void setup() {
  Serial.begin(115200);

  pinMode(FAN_PIN_A, OUTPUT);
  pinMode(FAN_PIN_B, OUTPUT);
  pinMode(PUMP_PIN_A, OUTPUT);
  pinMode(PUMP_PIN_B, OUTPUT);

  // PWM for pump (Motor 1) – ESP32 Arduino 3.x API: ledcAttach(pin, freq, resolution)
  ledcAttach(PUMP_PIN_A, PUMP_LEDC_FREQ, PUMP_LEDC_RES);
  ledcAttach(PUMP_PIN_B, PUMP_LEDC_FREQ, PUMP_LEDC_RES);
  ledcWrite(PUMP_PIN_A, 0);
  ledcWrite(PUMP_PIN_B, 0);

  // NeoPixel init (on-board)
  pixels.begin();
  pixels.setBrightness(NEOPIXEL_BRIGHTNESS);
  pixels.clear();
  pixels.show();
  neopixelSelfTest(); // confirms D15 + library are working

  // Make sure everything is off initially
  setFan(false);
  setPump(false);
  setGrowLight(false);

  dht.begin();

  // OLED on Grove 2 (I2C: D21 SDA, D22 SCL). Try both common addresses; use 100kHz to reduce NACK.
  delay(150);  // let OLED power up
  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.setClock(100000);  // 100 kHz – often more reliable than 400 kHz
  if (display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    oledFound = true;
  } else if (display.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
    oledFound = true;
  }
  if (oledFound) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println(F("Smart Greenhouse"));
    display.println(F("Starting..."));
    display.display();
  } else {
    Serial.println(F("OLED not found. Check wiring (Grove 2: SDA=D21, SCL=D22) and try 0x3C/0x3D."));
  }

  // Connect to Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Run task every 2 seconds
  timer.setInterval(2000L, readSensorsAndControl);
}

void loop() {
  Blynk.run();
  timer.run();
}

