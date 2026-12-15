#include <SPI.h>
#include <LoRa.h>
#include "config.h"
#include "protocol.h"

// Variables d'état
uint8_t nextPacketId = 1;
unsigned long lastTxTime = 0;

// Cache circulaire pour la détection de doublons
PacketSignature seenCache[DUPLICATE_CACHE_LEN];
uint8_t cacheIndex = 0;

// --- FONCTIONS UTILITAIRES ---

bool isDuplicate(uint8_t src, uint8_t id) {
    for (int i = 0; i < DUPLICATE_CACHE_LEN; i++) {
        if (seenCache[i].srcAddr == src && seenCache[i].packetId == id) {
            return true;
        }
    }
    return false;
}

void markAsSeen(uint8_t src, uint8_t id) {
    seenCache[cacheIndex].srcAddr = src;
    seenCache[cacheIndex].packetId = id;
    cacheIndex = (cacheIndex + 1) % DUPLICATE_CACHE_LEN;
}

void sendMeshPacket(MeshPacket &pkt) {
    LoRa.beginPacket();
    LoRa.write((uint8_t*)&pkt, sizeof(MeshPacket));
    LoRa.endPacket();
}

// --- INITIALISATION ---

void setup() {
    Serial.begin(9600);
    while (!Serial && millis() < 3000); // Attente non-bloquante si alimenté sur batterie

    // Initialisation du cache anti-doublon
    for (int i = 0; i < DUPLICATE_CACHE_LEN; i++) {
        seenCache[i] = {0, 0};
    }

    if (!LoRa.begin(LORA_FREQ)) {
        Serial.println("[ERREUR] Échec démarrage module LoRa !");
        while (1);
    }

    // Application des paramètres Couche Physique / MAC
    LoRa.setSpreadingFactor(LORA_SF);
    LoRa.setTxPower(LORA_TX_POWER);
    LoRa.setSyncWord(LORA_SYNC_WORD);
    LoRa.enableCrc();                       // desactive par defaut dans la librairie
    randomSeed(analogRead(0) + MY_NODE_ID); // Graine aléatoire unique par carte
    nextPacketId = random(1, 256);          // evite les faux doublons apres un redemarrage

    Serial.print("=== NŒUD LORA MESH INITIALISÉ | ID: ");
    Serial.print(MY_NODE_ID);
    Serial.println(" ===");
}

// --- BOUCLE PRINCIPALE ---

void loop() {
    // 1. RÉCEPTION (Tous les nœuds écoutent en permanence)
    int packetSize = LoRa.parsePacket();
    if (packetSize == sizeof(MeshPacket)) {
        MeshPacket rxPkt;
        LoRa.readBytes((uint8_t*)&rxPkt, sizeof(MeshPacket));

        // Simulation de distance en labo : B ignore ce qui vient directement de A
        #if (MY_NODE_ID == 3 && SIMULATE_DISTANCE_ON_B == 1)
        if (rxPkt.prevHop == 1) {
            Serial.println("[SIM] Paquet direct de A ignoré (hors de portée simulé)");
            return;
        }
        #endif

        // Filtrage 1 : Est-ce mon propre paquet qui me revient ?
        if (rxPkt.srcAddr == MY_NODE_ID) return;

        // Filtrage 2 : Ai-je déjà traité ce paquet ? (Anti-boucle)
        if (isDuplicate(rxPkt.srcAddr, rxPkt.packetId)) {
            Serial.print("[DROP] Doublon ignoré (Src:");
            Serial.print(rxPkt.srcAddr);
            Serial.print(" ID:");
            Serial.print(rxPkt.packetId);
            Serial.println(")");
            return;
        }
        markAsSeen(rxPkt.srcAddr, rxPkt.packetId);

        // Cas A : Le paquet est pour MOI (ou Broadcast)
        if (rxPkt.destAddr == MY_NODE_ID || rxPkt.destAddr == BROADCAST_ADDR) {
            Serial.print("[RX] Message reçu de Nœud ");
            Serial.print(rxPkt.srcAddr);
            Serial.print(" (via Nœud ");
            Serial.print(rxPkt.prevHop);
            Serial.print(" | RSSI: ");
            Serial.print(LoRa.packetRssi());
            Serial.print(" dBm) : ");
            Serial.println(rxPkt.payload);
        }

        // Cas B : Le paquet n'est pas uniquement pour moi -> DOIS-JE RELAYER ?
        if (rxPkt.destAddr != MY_NODE_ID) {
            if (rxPkt.ttl > 1) {
                rxPkt.ttl--;
                rxPkt.prevHop = MY_NODE_ID;

                // MAC : Délai aléatoire (Backoff) avant retransmission
                int backoff = random(MAC_BACKOFF_MIN_MS, MAC_BACKOFF_MAX_MS);
                delay(backoff);

                sendMeshPacket(rxPkt);
                Serial.print("[FWD] Paquet relayé (Src:");
                Serial.print(rxPkt.srcAddr);
                Serial.print(" -> Dest:");
                Serial.print(rxPkt.destAddr);
                Serial.print(" | TTL restant:");
                Serial.print(rxPkt.ttl);
                Serial.println(")");
            } else {
                Serial.println("[DROP] TTL expiré, paquet non relayé.");
            }
        }
    }

    // 2. ÉMISSION (Envoi périodique depuis le Nœud A, ou saisie via Moniteur Série)
    #if (MY_NODE_ID == 1)
    if (millis() - lastTxTime > TX_INTERVAL_MS) { // Envoi périodique, limite de 1 %
        MeshPacket txPkt = {};
        txPkt.srcAddr = MY_NODE_ID;
        txPkt.destAddr = 3; // Destiné au Nœud B
        txPkt.prevHop = MY_NODE_ID;
        txPkt.packetId = nextPacketId++;
        txPkt.ttl = DEFAULT_TTL;

        String msg = "Hello B depuis A #" + String(txPkt.packetId);
        msg.toCharArray(txPkt.payload, MAX_PAYLOAD_SIZE);
        txPkt.payloadLen = msg.length();

        markAsSeen(txPkt.srcAddr, txPkt.packetId);
        sendMeshPacket(txPkt);
        lastTxTime = millis();

        Serial.print("[TX] Envoyé vers Nœud ");
        Serial.print(txPkt.destAddr);
        Serial.print(" : ");
        Serial.println(txPkt.payload);
    }
    #endif
}
