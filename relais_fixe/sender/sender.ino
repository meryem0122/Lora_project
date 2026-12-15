
#include <SPI.h>
#include <LoRa.h>

// ==========================================
// 1. ADRESSAGE DES NOEUDS
// ==========================================

const byte ADDRESS_A = 0x50;
const byte ADDRESS_R = 0x51;
const byte ADDRESS_B = 0x52;

const byte LOCAL_ADDRESS = ADDRESS_A;

// ==========================================
// 2. PARAMETRES DU PROTOCOLE
// ==========================================

const byte INITIAL_TTL = 2;

uint16_t packetID = 0;

const String message = "AI agentic is the future";

// Temporisation non bloquante
unsigned long lastSendTime = 0;
const unsigned long SEND_INTERVAL = 60000UL;

// ==========================================
// 3. INITIALISATION
// ==========================================

void setup() {

  Serial.begin(115200);

  while (!Serial && millis() < 5000UL);

  Serial.println("LoRa Mesh - Sender A");

  if (!LoRa.begin(868E6)) {
    Serial.println("[ERROR] LoRa initialization failed");
    while (1);
  }

  // Configuration radio
  LoRa.setSpreadingFactor(8);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  LoRa.setPreambleLength(8);
  LoRa.setSyncWord(0x12);
  LoRa.setTxPower(10);
  LoRa.enableCrc();

  Serial.println("[INFO] LoRa initialized");
  Serial.println("[INFO] Local address: 0x50");
  Serial.println("[INFO] Sender ready");

  lastSendTime = millis();
}

// ==========================================
// 4. BOUCLE PRINCIPALE
// ==========================================

void loop() {

  if (millis() - lastSendTime >= SEND_INTERVAL) {

    sendMessage();

    lastSendTime = millis();
  }
}

// ==========================================
// 5. CONSTRUCTION ET EMISSION DU PAQUET
// ==========================================

void sendMessage() {

  byte source = LOCAL_ADDRESS;
  byte destination = ADDRESS_B;
  byte nextHop = ADDRESS_R;
  byte ttl = INITIAL_TTL;

  if (!LoRa.beginPacket()) {
    Serial.println("[ERROR] Cannot begin packet");
    return;
  }

  // En-tete reseau
  LoRa.write(source);
  LoRa.write(destination);
  LoRa.write(nextHop);

  // Packet ID sur 16 bits
  LoRa.write(highByte(packetID));
  LoRa.write(lowByte(packetID));

  LoRa.write(ttl);

  // Message utile
  LoRa.print(message);

  // Transmission radio
  if (LoRa.endPacket() != 1) {
    Serial.println("[ERROR] Transmission failed");
    return;
  }

  // Affichage des informations
  Serial.println();
  Serial.println("========== TX PACKET ==========");

  Serial.print("Source      : 0x");
  Serial.println(source, HEX);

  Serial.print("Destination : 0x");
  Serial.println(destination, HEX);

  Serial.print("Next Hop    : 0x");
  Serial.println(nextHop, HEX);

  Serial.print("Packet ID   : ");
  Serial.println(packetID);

  Serial.print("TTL         : ");
  Serial.println(ttl);

  Serial.print("Payload     : ");
  Serial.println(message);

  Serial.println("[TX] Transmission completed");
  Serial.println("===============================");

  // Identifiant du prochain paquet
  packetID++;
}
