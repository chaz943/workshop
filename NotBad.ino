#include <SPI.h>
#include <MFRC522.h>
#include <SD.h>
#include <Audio.h>

// ---------------- PIN CONFIG ----------------
#define RST_PIN   4       // RFID reset pin
#define SS_RFID   5       // RFID chip select
#define SS_SD     13      // SD card chip select

// I2S pins for MAX98357A
#define I2S_BCLK  26
#define I2S_LRC   25
#define I2S_DOUT  22

MFRC522 mfrc522(SS_RFID, RST_PIN);
Audio audio;

// ---------------- SETUP ---------------------
void setup() {
  Serial.begin(115200);
  SPI.begin();

  // Init SD card
  pinMode(SS_SD, OUTPUT);
  digitalWrite(SS_SD, HIGH);
  if (!SD.begin(SS_SD)) {
    Serial.println("❌ SD init failed!");
  } else {
    Serial.println("✅ SD card OK.");
  }

  // Init RFID
  pinMode(SS_RFID, OUTPUT);
  digitalWrite(SS_RFID, HIGH);
  mfrc522.PCD_Init();
  Serial.println("✅ RFID ready, tap a card...");

  // Init MAX98357A via I2S
  audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  audio.setVolume(15);   // volume 0-21
}

// ---------------- LOOP ----------------------
void loop() {
  digitalWrite(SS_SD, HIGH);    // disable SD
  digitalWrite(SS_RFID, LOW);   // enable RFID

  if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
    Serial.println("🎫 Card detected!");

    // Disable RFID, enable SD
    digitalWrite(SS_RFID, HIGH);  
    digitalWrite(SS_SD, LOW);     

    // Log card event
    File f = SD.open("/log.txt", FILE_APPEND);
    if (f) {
      f.println("Card tapped!");
      f.close();
      Serial.println("📝 Logged to SD.");
    } else {
      Serial.println("❌ SD write failed!");
    }

    // Play common song (track1.mp3 on SD card)
    Serial.println("▶ Playing MP3...");
    audio.connecttoFS(SD, "0002.mp3");

    // Keep playing until song ends
    while (audio.isRunning()) {
      audio.loop();
    }

    digitalWrite(SS_SD, HIGH);  // disable SD
  }

  // keep audio alive
  audio.loop();
}
