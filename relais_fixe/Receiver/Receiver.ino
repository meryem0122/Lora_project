
#include <SPI.h>
#include <LoRa.h>

// ==========================================
// 1. ADRESSAGE DES NOEUDS
// ==========================================

const byte ADDRESS_A = 0x50;
const byte ADDRESS_R = 0x51;
const byte ADDRESS_B = 0x52;

const byte LOCAL_ADDRESS = ADDRESS_B;

// ==========================================
// 2. PARAMETRES DU PROTOCOLE
// ==========================================

const byte HEADER_SIZE = 6;
const byte MAX_PAYLOAD_SIZE = 64;

// Detection du dernier paquet livre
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

  Serial.println("LoRa Mesh - Receiver B");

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
  Serial.println("[INFO] Local address: 0x52");
  Serial.println("[INFO] Receiver ready");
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

  // ========================================
  // 6. FILTRAGE DU PAQUET
  // ========================================

  if (nextHop != LOCAL_ADDRESS) {

    Serial.println("[IGNORE] Wrong Next Hop");
    return;
  }

  if (destination != LOCAL_ADDRESS) {

    Serial.println("[DROP] Wrong destination");
    return;
  }

  if (source != ADDRESS_A) {

    Serial.println("[DROP] Unknown source");
    return;
  }

  if (ttl == 0) {

    Serial.println("[DROP] TTL expired");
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

  // Memorisation du paquet
  lastPacketValid = true;
  lastSource = source;
  lastPacketID = packetID;
  lastPacketTime = millis();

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
  Serial.print(LoRa.packetRssi());
  Serial.println(" dBm");

  Serial.print("SNR         : ");
  Serial.print(LoRa.packetSnr());
  Serial.println(" dB");

  // Consommation du dernier saut
  ttl--;

  // ========================================
  // 8. LIVRAISON FINALE DU MESSAGE
  // ========================================

  Serial.println();
  Serial.println("[RX] MESSAGE DELIVERED");

  Serial.print("Original source : 0x");
  Serial.println(source, HEX);

  Serial.print("Message         : ");
  Serial.println(payload);

  Serial.print("Remaining TTL   : ");
  Serial.println(ttl);

  Serial.println("===============================");
}
