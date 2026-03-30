#include <SoftwareSerial.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

SoftwareSerial gsm(3, 2);
LiquidCrystal_I2C lcd(0x27, 16, 2);

const String ownerNumber = "780380984"; 
const String password    = "GSM";
const int relayPin       = 7;
const int unlockTime     = 10;

String message = "";

void setup() {
  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, HIGH); 

  Serial.begin(9600);
  gsm.begin(9600);

  lcd.init();
  lcd.backlight();
  lcd.print("SYSTEM RESET...");
  
  delay(12000); // Wait for Network Registration

  Serial.println("GSM INITIALIZATION ");
  
  gsm.println("AT");           delay(1000);
  gsm.println("AT+CMGF=1");    delay(1000); 
  
  Serial.println("Flushing SMS Memory...");
  gsm.println("AT+CMGD=1,4");  delay(2000); 

  gsm.println("AT+CNMI=2,2,0,0,0"); delay(1000); 
  
  // CALLER ID: Needed for the 'Call-to-Unlock' feature
  gsm.println("AT+CLIP=1");    delay(1000); 

  // FINAL HEALTH CHECK
  gsm.println("AT+CSQ");       delay(500); 
  gsm.println("AT+CBC");       delay(500); 

  lcd.clear();
  lcd.print("READY - LOCKED");
  Serial.println(" SYSTEM READY ");
}

void loop() {
  if (gsm.available()) {
    delay(4000); // Give time for the full SMS/Call string to arrive
    
    while (gsm.available()) {
      char c = gsm.read();
      message += c;
    }

    Serial.println("\n NEW SIGNAL INCOMING ");
    Serial.println(message);

    // 1. CHECK FOR VOICE CALL (RING)
    if (message.indexOf("RING") != -1) {
      if (message.indexOf(ownerNumber) != -1) {
        Serial.println("MATCH: Owner's Call Detected");
        gsm.println("ATH"); // Hang up
        unlockDoor("CALL ACCESS");
      } else {
        Serial.println("REJECT: Unauthorized Call.");
        gsm.println("ATH");
      }
    } 
    
    // 2. CHECK FOR SMS PASSWORD
    else if (message.indexOf(password) != -1) {
      if (message.indexOf(ownerNumber) != -1) {
        Serial.println("MATCH: Correct SMS Password!");
        unlockDoor("SMS ACCESS");
      } else {
        Serial.println("REJECT: Correct Password, Wrong Number.");
      }
    }

    message = ""; 
  }
}

void unlockDoor(String type) {
  lcd.clear();
  lcd.print("ACCESS GRANTED");
  lcd.setCursor(0, 1);
  lcd.print(type);

  digitalWrite(relayPin, LOW);
  
  for (int i = unlockTime; i > 0; i--) {
    Serial.print("Re-locking in: "); Serial.println(i);
    delay(1000);
  }

  digitalWrite(relayPin, HIGH);
  lcd.clear();
  lcd.print("READY - LOCKED");
  Serial.println("Door Relocked.");
}