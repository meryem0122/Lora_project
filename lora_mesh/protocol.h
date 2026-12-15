#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <Arduino.h>

#define BROADCAST_ADDR      0xFF    
#define DEFAULT_TTL         3       // nombre max de sauts 
#define MAX_PAYLOAD_SIZE    64      // taille max du message texte
#define DUPLICATE_CACHE_LEN 12     // memoire des n derniers paquets vus (12 mieux avec la capacite de notre carte)

// structure transmise sur les ondes (__attribute__((packed)) evite le bourrage mémoire (struct tres utiliser))
struct __attribute__((packed)) MeshPacket {
    uint8_t srcAddr;                    // tx origine
    uint8_t destAddr;                   // rx finale
    uint8_t prevHop;                    // dernier nœud ayant relayÉ le paquet
    uint8_t packetId;                   // id unique des paquets incrémenté par la tx origine
    uint8_t ttl;                        // time-to-tive (À décrémenter à chaque saut)
    uint8_t payloadLen;                 // longueur du texte
    char payload[MAX_PAYLOAD_SIZE];     // contenu utile (payload)
};

// struct pour pour le cache anti-boucle ou anti-doublon
struct PacketSignature {
    uint8_t srcAddr;
    uint8_t packetId;
};

#endif
