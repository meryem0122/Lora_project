# iot-lora-project

Protocole mesh maison au-dessus de LoRa brut (sans LoRaWAN), sur Arduino MKR WAN 1310.


## Structure

```text
iot-lora-project/
├── etape1_txrx/          Lien direct : chaque carte émet et reçoit
├── relais_fixe/          Démo de secours A -> R -> B, un sketch par rôle
│   ├── sender/           Carte A
│   ├── LoRa_Relay/       Carte R
│   └── Receiver/         Carte B
├── lora_mesh/            Code commun : le même pour toutes les cartes
│   ├── lora_mesh.ino
│   ├── config.h          Réglages et numéro de la carte
│   └── protocol.h        Format du paquet
├── docs/                 Plan et preuves de test
└── platformio.ini        Utilisé seulement pour lora_mesh/
```


## Liens

- Librairie LoRa : https://github.com/sandeepmistry/arduino-LoRa
- Git et workflows : https://www.stephane-robert.info/docs/developper/version/git/
- PlatformIO : https://www.youtube.com/watch?v=JmvMvIphMnY et http://youtube.com/playlist?list=PLLnAiBnVrkALvk_IJhDBAQQuDozkj6C34
- [Drive du projet](https://insalyonfrance-my.sharepoint.com/:f:/g/personal/rrazafindr_insa-lyon_fr/IgCv1EULTjlNTJkUc2dHds-FARquMgi1he3-3lVM7pZDDfc?e=jrpQCL) (compte INSA)
