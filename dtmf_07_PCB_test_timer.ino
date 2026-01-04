/*
     ____       __________              _ __  
   / __ \_____/_  __/ __ \____  ____  (_) /__
  / / / / ___/ / / / /_/ / __ \/ __ \/ / //_/
 / /_/ / /  _ / / / _, _/ /_/ / / / / / ,<   
/_____/_/  (_)_/ /_/ |_|\____/_/ /_/_/_/|_|  

DTMF ile röle kontrol, CM8870, Arduino AtMega 8PU
KASIM 2025 / İzmir / Türkiye

*/

/********************************************************************
  GLOBALS___GLOBALS___GLOBALS___GLOBALS___GLOBALS___GLOBALS___
 ********************************************************************/
#include <Wire.h>
#include <LiquidCrystal_I2C.h>       // https://github.com/ronaer/I2C_Lib_LiquidCrystal
LiquidCrystal_I2C lcd(0x3F, 16, 2);  //Kullandığımız LCD I²C adresi ve karakter satır sayısı

#define RING_PIN 2    // Gelen çağrı algılama
#define Q1 3          // 8870 Dijital çıkış okuma Q1
#define Q2 4          // 8870 Dijital çıkış okuma Q2
#define Q3 5          // 8870 Dijital çıkış okuma Q3
#define Q4 6          // 8870 Dijital çıkış okuma Q4
#define DTMF_STD 7    // 8870 Delayed Steering
#define RELAY_LINE 8  // Hat açma / kapama rölesi
#define open 9        // İşlem rölesi 1
#define close 10      // İşlem rölesi 2
#define buzzer 11     // Buzzer PIN

unsigned long lastRingTime = 0;  //  Son zil zamanını kaydeder
unsigned long lineRelayOpenTime = 0;
int ringCount = 0;            //  Zil sayacı
const int ringThreshold = 6;  //  Hattın açılması için gereken zil sayısı
unsigned long lastActivityTime = 0;
const unsigned long activityTimeout = 20000;  // 20 saniye 
const unsigned long RING_DEBOUNCE = 1000;     // ms

/********************************************************************
  SETUP___SETUP___SETUP___SETUP___SETUP___SETUP___SETUP___SETUP___
 ********************************************************************/
void setup() {

  pinMode(RING_PIN, INPUT_PULLUP);  //  RING pini giriş, LOW olduğunda aktif!
  pinMode(Q1, INPUT);
  pinMode(Q2, INPUT);
  pinMode(Q3, INPUT);
  pinMode(Q4, INPUT);
  pinMode(DTMF_STD, INPUT);
  pinMode(open, OUTPUT);
  pinMode(close, OUTPUT);
  pinMode(RELAY_LINE, OUTPUT);

  digitalWrite(open, LOW);
  digitalWrite(close, LOW);
  digitalWrite(RELAY_LINE, LOW);  // Başlangıçta hat kapalı
  delay(1000);
  sysReady();
  Serial.begin(9600);
  delay(100);
  Serial.println("Sistem Hazır!");

  lcd.begin();  //LCD başlasın
  lcd.clear();  // ve ekran temizlensin
  lcd.setCursor(0, 0);
  lcd.print("Sistem HAZIR!");
  lcd.setCursor(0, 1);
  lcd.print("Dr.TRonikYouTube");
  RELAY_TEST();
}

/********************************************************************
  LOOP__LOOP__LOOP__LOOP__LOOP__LOOP__LOOP__LOOP__LOOP__LOOP__LOOP__
 ********************************************************************/
void loop() {

  //  Zil algılama
  if (digitalRead(RING_PIN) == LOW) {
    if (millis() - lastRingTime > RING_DEBOUNCE) {  // 1 saniyelik debounce
      ringCount++;
      lastRingTime = millis();
      Serial.print("Zil sayısı: ");
      Serial.println(ringCount);
      tone(buzzer, 400, 40);
      delay(50);
      tone(buzzer, 800, 40);
    }
  }

  //  Belirlenen çalmadan sonra hattı aç
  if (ringCount >= ringThreshold && digitalRead(RELAY_LINE) == LOW) {
    digitalWrite(RELAY_LINE, HIGH);
    Serial.println("Hat açıldı - Çağrı kabul edildi.");
    tone(buzzer, 1000, 150);

    lastActivityTime = millis();  //  Aktivite süresi başlar
    ringCount = 0;
  }


  if (digitalRead(DTMF_STD) == HIGH) {  // Geçerli DTMF tonu varsa
    lastActivityTime = millis();        //  DTMF gelince aktivite yenile
    Serial.println("DTMF_STD!");
    tone(buzzer, 800, 40);
    delay(45);
    tone(buzzer, 400, 40);

    int code = readDTMF();
    delay(800);
    Serial.print("DTMF kod: ");
    Serial.println(code);
    lcd.clear();  // ve ekran temizlensin
    lcd.setCursor(0, 0);
    lcd.print("*DTMF ALGILANDI*");
    lcd.setCursor(0, 1);
    lcd.print("TON: ") + lcd.print(code);

    //1000
    if (code == 8) {
      digitalWrite(close, LOW);  // Röle2 Off
      digitalWrite(open, HIGH);  // Röle1 ON
      Serial.println("1.Röle Açıldı");
      tone(buzzer, 600, 75);
    }
    //1001
    if (code == 9) {
      digitalWrite(open, LOW);    // Röle1 off
      digitalWrite(close, HIGH);  // Röle2 On
      Serial.println("2.Röle Açıldı");
      tone(buzzer, 650, 75);
    }
    //1010
    if (code == 10) {
      lcd.clear();  // ve ekran temizlensin
      lcd.setCursor(0, 0);
      lcd.print("HAT");
      lcd.setCursor(0, 1);
      lcd.print("KAPATILIYOR!");
      delay(1500);
      digitalWrite(open, LOW);        // Röle1 off
      digitalWrite(close, LOW);       // Röle2 On
      digitalWrite(RELAY_LINE, LOW);  // HAT Off
      Serial.println("HAT KAPALI");
      sysOff();
    }
  }


  //  AKTİVİTE YOKSA Otomatik KAPATMA
  // ------------------------------------------------------
  if (digitalRead(RELAY_LINE) == HIGH) {  // Hat açıksa
    if (millis() - lastActivityTime > activityTimeout) {

      // Tüm röleleri kapat
      digitalWrite(open, LOW);
      digitalWrite(close, LOW);
      digitalWrite(RELAY_LINE, LOW);

      Serial.println("Zaman aşımı → Hat ve röleler kapatıldı");
      sysOff();  // Sesli bildirim
    }
  }
  // ------------------------------------------------------
}

/********************************************************************
  VOIDs__VOIDs__VOIDs__VOIDs__VOIDs__VOIDs__VOIDs__VOIDs__VOIDs__VOIDs
********************************************************************/
//Başlangıç
void sysReady() {
  tone(buzzer, 261, 100);  // Do (C4),
  delay(100);
  tone(buzzer, 293, 100);  // Re (D4)
  delay(100);
  tone(buzzer, 329, 100);  // Mi (E4)
  delay(100);
  tone(buzzer, 349, 100);  // Fa (F4)
  delay(100);
}
//Gelen DTMF yi binary olarak çöz ve geri loop a gönder:
int readDTMF() {
  return (digitalRead(Q4) << 3) | (digitalRead(Q3) << 2) | (digitalRead(Q2) << 1) | (digitalRead(Q1) << 0);
}
// KAPAT
void sysOff() {
  tone(buzzer, 349, 100);  // Fa (F4)
  delay(100);
  tone(buzzer, 329, 100);  // Mi (E4)
  delay(100);
  tone(buzzer, 293, 100);  // Re (D4)
  delay(100);
  tone(buzzer, 261, 100);  // Do (C4),
  delay(100);
  lcd.clear();  // ve ekran temizlensin
  lcd.setCursor(0, 0);
  lcd.print("Sistem HAZIR!");
  lcd.setCursor(0, 1);
  lcd.print("ARAMA BEKLENiYOR");
}
//Gerekirse Röle Test
void RELAY_TEST() {
  digitalWrite(RELAY_LINE, HIGH);
  tone(buzzer, 1000, 150);
  delay(150);
  digitalWrite(close, HIGH);
  tone(buzzer, 600, 75);
  delay(150);
  digitalWrite(open, HIGH);
  tone(buzzer, 650, 75);
  delay(800);
  digitalWrite(open, LOW);
  delay(150);
  digitalWrite(close, LOW);
  delay(150);
  digitalWrite(RELAY_LINE, LOW);
}


/*
📌//___:
📩 bilgi@ronaer.com
🟩 https://whatsapp.com/channel/0029VaxtFPiLSmbgUryuGs0E
📷 https://www.instagram.com/dr.tronik2023/   
📺 www.youtube.com/c/DrTRonik 
PCBWay: https://www.pcbway.com/project/member/shareproject/?bmbno=A0E12018-0BBC-4C
*/