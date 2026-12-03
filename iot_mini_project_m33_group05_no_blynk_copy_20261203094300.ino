#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h> // ไลบรารีสำหรับจอชิป SH1106
#include <DHT.h>

#define MQ2_PIN       34    // ขา AOUT ต่อ GPIO34
#define DHT_PIN       4     // ขาสัญญาณ DHT11 ต่อ GPIO4
#define BUZZER_PIN    25    // ขาสัญญาณ Buzzer ต่อ GPIO25

#define DHTTYPE       DHT11 
#define GAS_THRESHOLD 20000

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64

// ประกาศตัวแปรหน้าจอสำหรับชิป SH1106
Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

DHT dht(DHT_PIN, DHTTYPE);

// ตัวแปรสำหรับคุมจังหวะเสียงร้องเตือน (ติ๊ด-ติ๊ด)
bool buzzerState = false;
unsigned long previousBuzzerMillis = 0;
const long beepInterval = 200; // ความเร็วในการร้องเตือน (มิลลิวินาที)
const int buzzerFreq = 2000;   // ความถี่เสียง (Hz) ปรับได้ตั้งแต่ 500 - 4000

void setup() {
  Serial.begin(115200);

  pinMode(BUZZER_PIN, OUTPUT);
  noTone(BUZZER_PIN); // เริ่มต้นปิดเสียงเตือนทันที

  dht.begin();

  // เริ่มต้นการทำงานของหน้าจอ SH1106 (Address 0x3C)
  if(!display.begin(0x3C, true)) { 
    Serial.println(F("ไม่สามารถเชื่อมต่อ OLED Display ได้!"));
    for(;;);
  }

  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(15, 25);
  display.println(F("System Warming Up..."));
  display.display();
  delay(2000); // อุ่นเครื่อง 2 วินาที
}

void loop() {
  int rawAnalog = analogRead(MQ2_PIN);
  int gasPPM = map(rawAnalog, 0, 4095, 0, 100000); 

  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  Serial.print("Gas PPM: ");
  Serial.print(gasPPM);
  Serial.print(" | Temp: ");
  Serial.print(temp);
  Serial.println(" C");

  // === ลอจิกการแสดงผลบน OLED ===
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("GAS LEVEL (PPM):"));

  display.setTextSize(3);
  display.setCursor(0, 18);
  display.print(gasPPM);

  // === ลอจิกการตัดสินใจและแจ้งเตือน ===
  if (gasPPM >= GAS_THRESHOLD) {
    // --- สถานะอันตราย: ใช้ tone() สลับกับ noTone() เป็นจังหวะ ---
    unsigned long currentMillis = millis();
    if (currentMillis - previousBuzzerMillis >= beepInterval) {
      previousBuzzerMillis = currentMillis;
      buzzerState = !buzzerState;
      
      if (buzzerState) {
        tone(BUZZER_PIN, buzzerFreq); // ส่งสัญญาณเสียงความถี่ 2000 Hz
      } else {
        noTone(BUZZER_PIN);           // หยุดส่งสัญญาณเสียง
      }
    }

    display.setTextSize(1);
    display.setCursor(0, 52);
    display.println(F("STATUS: DANGER!!"));
  } else {
    // --- สถานะปกติ: ปิดเสียง Buzzer ---
    buzzerState = false;
    noTone(BUZZER_PIN);

    display.setTextSize(1);
    display.setCursor(0, 52);
    display.println(F("STATUS: NORMAL"));
  }

  display.display();
  delay(100);
}