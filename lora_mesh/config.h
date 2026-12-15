#ifndef CONFIG_H
#define CONFIG_H

// ============================================================
// Reglages du noeud. Valeurs PROVISOIRES, a valider en reunion.
// ============================================================

// A changer sur chaque carte, en local (ne pas pousser ce changement)
// 1 = A (emetteur), 2 = R (relais), 3 = B (destinataire)
#ifndef MY_NODE_ID
#define MY_NODE_ID              1
#endif

// --- Radio : IDENTIQUE sur toutes les cartes ---
#define LORA_FREQ               868100000   // Hz, sous-bande 868.0-868.6 MHz
#define LORA_SF                 7
#define LORA_TX_POWER           14          // dBm, maximum autorise
#define LORA_SYNC_WORD          0x42        // propre au groupe, a tester

// --- MAC ---
#define MAC_BACKOFF_MIN_MS      50
#define MAC_BACKOFF_MAX_MS      300
#define TX_INTERVAL_MS          15000UL     // 70 octets en SF7 = 128 ms -> 13 s minimum pour 1 %

// --- Test en labo ---
// 1 : B ignore ce qui vient directement de A, comme s'il etait trop loin
#define SIMULATE_DISTANCE_ON_B  1

#endif
