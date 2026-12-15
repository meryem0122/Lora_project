/*
 * Projet IoT 5TC - LoRa Mesh
 * Etape 1 : communication LoRa directe (emission + reception sur chaque carte)
 * Meme sketch pour toutes les cartes : changer uniquement NODE_ID avant de flasher.
 * Serial Monitor : 9600 bauds, "New Line". Antenne branchee avant toute emission.
 */

#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>

// ---------- Configuration (identique sur toutes les cartes sauf NODE_ID) ----------
#define NODE_ID        1         // 1, 2, 3, ... : a changer pour chaque carte

#define LORA_FREQ      868.1E6   // sous-bande 868.0-868.6 MHz (1 % duty cycle)
#define LORA_SF        7         // SF7 = paquets les plus courts
#define LORA_BW        125E3
#define LORA_CR        5         // coding rate 4/5
#define LORA_SYNC      0x2B      // sync word du groupe
#define LORA_TX_POWER  14        // la librairie met 17 dBm par defaut -> 14

unsigned long txCounter = 0;

void setup() {
  Serial.begin(9600);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 5000) {}   // attend le moniteur max 5 s

  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("[ERR] Initialisation LoRa echouee (firmware Murata ? carte ?)");
    while (true) { delay(1000); }
  }

  LoRa.setSpreadingFactor(LORA_SF);
  LoRa.setSignalBandwidth(LORA_BW);
  LoRa.setCodingRate4(LORA_CR);
  LoRa.setSyncWord(LORA_SYNC);
  LoRa.setTxPower(LORA_TX_POWER);
  LoRa.enableCrc();

  Serial.print("[INIT] Noeud ");
  Serial.print(NODE_ID);
  Serial.print(" pret | 868.1 MHz SF");
  Serial.print(LORA_SF);
  Serial.print(" BW125 CR4/");
  Serial.print(LORA_CR);
  Serial.print(" sync=0x");
  Serial.print(LORA_SYNC, HEX);
  Serial.print(" pwr=");
  Serial.print(LORA_TX_POWER);
  Serial.println(" dBm");
  Serial.println("Tapez un message puis Entree pour l'envoyer.");
}

void sendMessage(const String& text) {
  String msg = "N" + String(NODE_ID) + " #" + String(txCounter) + " : " + text;

  unsigned long t = millis();
  LoRa.beginPacket();
  LoRa.print(msg);
  LoRa.endPacket();              // bloquant jusqu'a la fin de l'emission
  unsigned long toa = millis() - t;

  Serial.print("[TX] \"");
  Serial.print(msg);
  Serial.print("\" | ");
  Serial.print(msg.length());
  Serial.print(" octets | duree emission ~");
  Serial.print(toa);
  Serial.println(" ms");

  txCounter++;
}

void loop() {
  // 1) Reception
  int packetSize = LoRa.parsePacket();
  if (packetSize > 0) {
    String msg = "";
    while (LoRa.available()) {
      msg += (char)LoRa.read();
    }
    Serial.print("[RX] \"");
    Serial.print(msg);
    Serial.print("\" | ");
    Serial.print(packetSize);
    Serial.print(" octets | RSSI=");
    Serial.print(LoRa.packetRssi());
    Serial.print(" dBm | SNR=");
    Serial.print(LoRa.packetSnr());
    Serial.println(" dB");
  }

  // 2) Emission depuis le Serial Monitor
  if (Serial.available()) {
    String text = Serial.readStringUntil('\n');
    text.trim();
    if (text.length() > 0) {
      sendMessage(text);
    }
  }
}
