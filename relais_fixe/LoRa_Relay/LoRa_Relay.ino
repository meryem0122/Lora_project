
#include <SPI.h>
#include <LoRa.h>

// ==========================================
// 1. ADRESSAGE DES NOEUDS
// ==========================================

const byte ADDRESS_A = 0x50;
const byte ADDRESS_R = 0x51;
const byte ADDRESS_B = 0x52;

const byte LOCAL_ADDRESS = ADDRESS_R;

// ==========================================
// 2. PARAMETRES DU PROTOCOLE
// ==========================================

const byte HEADER_SIZE = 6;
const byte MAX_PAYLOAD_SIZE = 64;

// Detection du dernier paquet retransmis
bool lastPacketValid = false;
byte lastSource = 0;
uint16_t lastPacketID = 0;

unsigned long lastPacketTime = 0;
const unsigned long DUPLICATE_TIMEOUT = 300000UL;

// ==========================================
// 3. INITIALISATION
// ==========================================

void setup() {

  Serial.begin(115200);

  while (!Serial && millis() < 5000UL);

  Serial.println("LoRa Mesh - Relay R");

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
  Serial.println("[INFO] Local address: 0x51");
  Serial.println("[INFO] Relay ready");
}

// ==========================================
// 4. BOUCLE PRINCIPALE
// ==========================================

void loop() {

  int packetSize = LoRa.parsePacket();

  if (packetSize <= 0) {
    return;
  }

  // Verification de la taille du paquet
  if (packetSize < HEADER_SIZE ||
      packetSize > HEADER_SIZE + MAX_PAYLOAD_SIZE) {

    while (LoRa.available()) {
      LoRa.read();
    }

    Serial.println("[DROP] Invalid packet size");
    return;
  }

  // ========================================
  // 5. LECTURE DE L'EN-TETE
  // ========================================

  byte source = LoRa.read();
  byte destination = LoRa.read();
  byte nextHop = LoRa.read();

  byte idHigh = LoRa.read();
  byte idLow = LoRa.read();

  uint16_t packetID =
      ((uint16_t)idHigh << 8) | idLow;

  byte ttl = LoRa.read();

  // Lecture du message
  String payload = "";

  while (LoRa.available()) {
    payload += (char)LoRa.read();
  }

  // Mesures radio avant retransmission
  int rssi = LoRa.packetRssi();
  float snr = LoRa.packetSnr();

  // ========================================
  // 6. FILTRAGE DU PAQUET
  // ========================================

  if (nextHop != LOCAL_ADDRESS) {
    Serial.println("[IGNORE] Wrong Next Hop");
    return;
  }

  if (source != ADDRESS_A ||
      destination != ADDRESS_B) {

    Serial.println("[DROP] Unknown route");
    return;
  }

  if (ttl <= 1) {
    Serial.println("[DROP] Insufficient TTL");
    return;
  }

  // Detection des doublons
  if (lastPacketValid &&
      source == lastSource &&
      packetID == lastPacketID &&
      millis() - lastPacketTime < DUPLICATE_TIMEOUT) {

    Serial.println("[DROP] Duplicate packet");
    return;
  }

  // ========================================
  // 7. AFFICHAGE DU PAQUET RECU
  // ========================================

  Serial.println();
  Serial.println("========== RX PACKET ==========");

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
  Serial.println(payload);

  Serial.print("RSSI        : ");
  Serial.print(rssi);
  Serial.println(" dBm");

  Serial.print("SNR         : ");
  Serial.print(snr);
  Serial.println(" dB");

  // ========================================
  // 8. MISE A JOUR DE L'EN-TETE
  // ========================================

  nextHop = ADDRESS_B;
  ttl--;

  // ========================================
  // 9. RETRANSMISSION VERS B
  // ========================================

  if (!LoRa.beginPacket()) {
    Serial.println("[ERROR] Cannot begin packet");
    return;
  }

  LoRa.write(source);
  LoRa.write(destination);
  LoRa.write(nextHop);

  LoRa.write(highByte(packetID));
  LoRa.write(lowByte(packetID));

  LoRa.write(ttl);
  LoRa.print(payload);

  if (LoRa.endPacket() != 1) {
    Serial.println("[ERROR] Forwarding failed");
    return;
  }

  // Memorisation du paquet retransmis
  lastPacketValid = true;
  lastSource = source;
  lastPacketID = packetID;
  lastPacketTime = millis();

  // ========================================
  // 10. AFFICHAGE DU PAQUET RETRANSMIS
  // ========================================

  Serial.println();
  Serial.println("======= FORWARDED PACKET =======");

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
  Serial.println(payload);

  Serial.println("[RELAY] Forwarding completed");
  Serial.println("===============================");
}
