/*
 * Récepteur LoRa - Heltec WiFi LoRa 32 V3
 * 
 * Ce code reçoit les données de poids envoyées par l'émetteur via LoRa
 * et les affiche sur l'écran OLED intégré
 * 
 * Aucune connexion externe requise (juste l'antenne LoRa)
 */

#include "LoRaWan_APP.h"
#include "HT_SSD1306Wire.h"

// ===================== Configuration LoRa =====================
// DOIT ÊTRE IDENTIQUE À L'ÉMETTEUR
#define RF_FREQUENCY        868E6    // Fréquence LoRa (868 MHz pour Europe)
#define LORA_BANDWIDTH      0        // 0: 125 kHz
#define LORA_SPREADING_FACTOR 7      // SF7 à SF12
#define LORA_CODINGRATE     1        // 1: 4/5
#define LORA_PREAMBLE_LENGTH 8
#define LORA_SYMBOL_TIMEOUT  0
#define LORA_FIX_LENGTH_PAYLOAD_ON false
#define LORA_IQ_INVERSION_ON false

#define RX_TIMEOUT_VALUE 1000
#define BUFFER_SIZE 64

char rxPacket[BUFFER_SIZE];

// ===================== Configuration Écran OLED =====================
SSD1306Wire display(0x3c, 500000, SDA_OLED, SCL_OLED, GEOMETRY_128_64, RST_OLED);

// ===================== Variables =====================
static RadioEvents_t RadioEvents;
bool lora_idle = true;

float receivedWeight = 0.0;
int receivedCounter = 0;
int totalPackets = 0;
int16_t lastRssi = 0;
int8_t lastSnr = 0;
unsigned long lastReceiveTime = 0;
bool dataReceived = false;

// ===================== Prototypes =====================
void OnRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr);
void OnRxTimeout(void);
void OnRxError(void);
void initDisplay();
void initLoRa();
void updateDisplay();
void parsePacket(char *packet);

// ===================== Setup =====================
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== Récepteur LoRa ===");
  
  // Initialisation écran OLED
  initDisplay();
  
  // Initialisation LoRa
  initLoRa();
  
  Serial.println("En attente de données...");
}

// ===================== Loop =====================
void loop() {
  if (lora_idle) {
    lora_idle = false;
    Serial.println("Écoute en cours...");
    Radio.Rx(0);  // Mode réception continue
  }
  
  // Traitement LoRa
  Radio.IrqProcess();
  
  // Mise à jour affichage
  updateDisplay();
  
  delay(50);
}

// ===================== Initialisation Écran =====================
void initDisplay() {
  pinMode(Vext, OUTPUT);
  digitalWrite(Vext, LOW);  // Alimentation écran
  delay(100);
  
  display.init();
  display.setFont(ArialMT_Plain_10);
  display.clear();
  display.drawString(0, 0, "Initialisation...");
  display.display();
}

// ===================== Initialisation LoRa =====================
void initLoRa() {
  Serial.println("Initialisation LoRa...");
  display.clear();
  display.drawString(0, 0, "Init LoRa...");
  display.display();
  
  Mcu.begin(HELTEC_BOARD, SLOW_CLK_TPYE);
  
  RadioEvents.RxDone = OnRxDone;
  RadioEvents.RxTimeout = OnRxTimeout;
  RadioEvents.RxError = OnRxError;
  
  Radio.Init(&RadioEvents);
  Radio.SetChannel(RF_FREQUENCY);
  
  Radio.SetRxConfig(
    MODEM_LORA,
    LORA_BANDWIDTH,
    LORA_SPREADING_FACTOR,
    LORA_CODINGRATE,
    0,  // AFC bandwidth (non utilisé)
    LORA_PREAMBLE_LENGTH,
    LORA_SYMBOL_TIMEOUT,
    LORA_FIX_LENGTH_PAYLOAD_ON,
    0,     // Payload length (si fixe)
    true,  // CRC on
    0,     // Freq hopping off
    0,     // Hop period
    LORA_IQ_INVERSION_ON,
    true   // RX continuous
  );
  
  Serial.println("LoRa initialisé!");
}

// ===================== Callback Réception =====================
void OnRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr) {
  // Copier les données reçues
  memcpy(rxPacket, payload, size);
  rxPacket[size] = '\0';
  
  // Stocker les métriques
  lastRssi = rssi;
  lastSnr = snr;
  lastReceiveTime = millis();
  dataReceived = true;
  totalPackets++;
  
  Serial.printf("\n=== Paquet reçu ===\n");
  Serial.printf("Données: %s\n", rxPacket);
  Serial.printf("RSSI: %d dBm\n", rssi);
  Serial.printf("SNR: %d dB\n", snr);
  Serial.printf("Taille: %d octets\n", size);
  
  // Parser le paquet
  parsePacket(rxPacket);
  
  Radio.Sleep();
  lora_idle = true;
}

void OnRxTimeout(void) {
  Serial.println("RX timeout");
  Radio.Sleep();
  lora_idle = true;
}

void OnRxError(void) {
  Serial.println("RX erreur CRC");
  Radio.Sleep();
  lora_idle = true;
}

// ===================== Parser le paquet =====================
void parsePacket(char *packet) {
  // Format attendu: "W:123.45;C:001"
  char *ptr;
  
  // Extraire le poids (après "W:")
  ptr = strstr(packet, "W:");
  if (ptr != NULL) {
    receivedWeight = atof(ptr + 2);
  }
  
  // Extraire le compteur (après "C:")
  ptr = strstr(packet, "C:");
  if (ptr != NULL) {
    receivedCounter = atoi(ptr + 2);
  }
  
  Serial.printf("Poids parsé: %.2f g\n", receivedWeight);
  Serial.printf("Compteur parsé: %d\n", receivedCounter);
}

// ===================== Mise à jour Affichage =====================
void updateDisplay() {
  display.clear();
  
  // Titre
  display.setFont(ArialMT_Plain_10);
  display.drawString(0, 0, "RECEPTEUR LoRa");
  display.drawLine(0, 12, 128, 12);
  
  if (dataReceived) {
    // Poids reçu
    display.setFont(ArialMT_Plain_24);
    char weightStr[16];
    sprintf(weightStr, "%.1f g", receivedWeight);
    display.drawString(10, 16, weightStr);
    
    // Informations de réception
    display.setFont(ArialMT_Plain_10);
    
    char rssiStr[32];
    sprintf(rssiStr, "RSSI:%d SNR:%d", lastRssi, lastSnr);
    display.drawString(0, 42, rssiStr);
    
    char pktStr[32];
    sprintf(pktStr, "Pkt#%d | Total:%d", receivedCounter, totalPackets);
    display.drawString(0, 54, pktStr);
    
    // Indicateur de fraîcheur des données
    unsigned long age = millis() - lastReceiveTime;
    if (age > 10000) {
      display.drawString(100, 0, "OLD");
    } else {
      display.drawString(100, 0, "OK");
    }
    
  } else {
    // En attente
    display.setFont(ArialMT_Plain_16);
    display.drawString(10, 25, "En attente...");
  }
  
  display.display();
}
