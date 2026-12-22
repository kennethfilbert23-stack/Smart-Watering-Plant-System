#define BLYNK_TEMPLATE_ID   "TMPL6-OpkR2yF"
#define BLYNK_TEMPLATE_NAME "Plant Watering System"
#define BLYNK_AUTH_TOKEN    "u6h6go6sg6kHcM4i-R5X-zgSSjKpeo3V"

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>

// Define Pin
#define SOIL_PIN  33
#define LDR_PIN   34
#define DHT_PIN   26
#define RELAY_PIN 4

#define DHTTYPE DHT22
DHT dht(DHT_PIN, DHTTYPE);

LiquidCrystal_I2C lcd(0x27, 16, 2);
BlynkTimer timer;

char ssid[] = "Life";
char pass[] = "yagimanaya";

int blynkButtonState = 0;
bool statusPompaTerakhir = false;

void Sensor_Kontrol() {
//Baca Kelembapan Tanah
  int rawSoil = analogRead(SOIL_PIN);
  int soilPct = map(rawSoil, 4095, 1500, 0, 100);
  soilPct = constrain(soilPct, 0, 100);

//Baca Sensor Cahaya
  int rawLDR = analogRead(LDR_PIN);
  int lightPct = map(rawLDR, 4095, 200, 0, 100);
  lightPct = constrain(lightPct, 0, 100);

//Baca Suhu & Kelembapan Udara DHT22
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  bool dhtValid = !isnan(temp) && !isnan(hum);
  if (!dhtValid) {
    temp = 28.0;
    hum = 60.0;
  }

//Kirim Data ke Blynk
  if (Blynk.connected()) {
    Blynk.virtualWrite(V0, soilPct);
    Blynk.virtualWrite(V2, rawSoil);
    if (dhtValid) {
      Blynk.virtualWrite(V3, temp);
      Blynk.virtualWrite(V4, hum);
    }
    Blynk.virtualWrite(V5, lightPct);
  }

//Logika Penyiraman
  bool nyalakanPompa = false;
  const char* statusTeks = "OFF";

  bool kondisiTerikPanas = (lightPct > 75 && temp > 33.0);
  bool penguapanTinggi   = (temp > 30.0 || hum < 50.0);

  if (blynkButtonState == 1 && Blynk.connected()) {
    nyalakanPompa = true;
    statusTeks = "BTN-ON";
  } 
  else {
    if (rawSoil < 2400) {
      nyalakanPompa = false;
      statusTeks = "OFF-BSH";
    }
    else if (kondisiTerikPanas && rawSoil <= 3600) {
      nyalakanPompa = false;
      statusTeks = "HOLD-PNS";
    }
    else if (rawSoil > 3057 || (penguapanTinggi && rawSoil > 2800)) {
      nyalakanPompa = true;
      statusTeks = penguapanTinggi ? "ON-PANAS" : "ON";
    }
    else {
      nyalakanPompa = statusPompaTerakhir;
      statusTeks = nyalakanPompa ? "ON" : "OFF";
    }
  }

//Menyalakan Pompa
  digitalWrite(RELAY_PIN, nyalakanPompa ? HIGH : LOW);

  if (nyalakanPompa != statusPompaTerakhir) {
    delay(150);
    lcd.init();
    lcd.backlight();
    statusPompaTerakhir = nyalakanPompa;
  }

//Serial Monitor
  Serial.printf("Soil:%d%% (%d) | T:%.1fC H:%.0f%% | L:%d%% | Pump:%s\n", soilPct, rawSoil, temp, hum, lightPct, statusTeks);

  char baris0[17];
  char baris1[17];

  if (dhtValid) {
    snprintf(baris0, sizeof(baris0), "S:%d%% T:%dC H:%d", soilPct, (int)round(temp), (int)round(hum));
  } else {
    snprintf(baris0, sizeof(baris0), "S:%d%% DHT:ERR", soilPct);
  }

  snprintf(baris1, sizeof(baris1), "L:%d%% P:%s", lightPct, statusTeks);

  char out0[17];
  char out1[17];
  snprintf(out0, sizeof(out0), "%-16s", baris0);
  snprintf(out1, sizeof(out1), "%-16s", baris1);

  lcd.setCursor(0, 0);
  lcd.print(out0);

  lcd.setCursor(0, 1);
  lcd.print(out1);
}

BLYNK_WRITE(V1) {
  blynkButtonState = param.asInt();
}

void setup() {
  Serial.begin(115200);
  
  dht.begin();
  lcd.init();
  lcd.backlight();
  
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);

  lcd.setCursor(1, 0);
  lcd.print("System Loading");
  for (int a = 0; a <= 15; a++) {
    lcd.setCursor(a, 1);
    lcd.print(".");
    delay(150);
  }
  lcd.clear();

  WiFi.begin(ssid, pass);
  Blynk.config(BLYNK_AUTH_TOKEN);

  timer.setInterval(2000L, Sensor_Kontrol);
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.run();
  }
  timer.run();
}