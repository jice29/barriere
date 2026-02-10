/*
 * Émetteur LoRa - Heltec WiFi LoRa 32 V3 avec capteur HX711
 * 
 * Ce code lit le poids depuis un capteur HX711 et l'envoie via LoRa
 * Affichage sur l'écran OLED intégré
 * 
 * Connexions HX711:
 *   - VCC  -> 3.3V
 *   - GND  -> GND
 *   - DT   -> GPIO 7
 *   - SCK  -> GPIO 6
 */

#include "LoRaWan_APP.h"
#include "HT_SSD1306Wire.h"
#include "HX711.h"

// ===================== Configuration HX711 =====================
#define HX711_DT_PIN   7   // Data pin
#define HX711_SCK_PIN  6   // Clock pin

// Facteur de calibration (à ajuster selon votre cellule de charge)
#define CALIBRATION_FACTOR  420.0  

HX711 scale;

// ===================== Configuration LoRa =====================
#define RF_FREQUENCY        868E6    // Fréquence LoRa (868 MHz pour Europe)
#define TX_OUTPUT_POWER     14       // Puissance en dBm (max 22)
#define LORA_BANDWIDTH      0        // 0: 125 kHz
#define LORA_SPREADING_FACTOR 7      // SF7 à SF12
#define LORA_CODINGRATE     1        // 1: 4/5
#define LORA_PREAMBLE_LENGTH 8
#define LORA_SYMBOL_TIMEOUT  0
#define LORA_FIX_LENGTH_PAYLOAD_ON false
#define LORA_IQ_INVERSION_ON false

#define BUFFER_SIZE 64
char txPacket[BUFFER_SIZE];

// ===================== Configuration Écran OLED =====================
SSD1306Wire display(0x3c, 500000, SDA_OLED, SCL_OLED, GEOMETRY_128_64, RST_OLED);

// ===================== Variables =====================
static RadioEvents_t RadioEvents;
bool lora_idle = true;

unsigned long lastSendTime = 0;
const unsigned long sendInterval = 5000;  // Envoi toutes les 5 secondes

float weight = 0.0;
int packetCounter = 0;

// ===================== Prototypes =====================
void OnTxDone(void);
void OnTxTimeout(void);
void initDisplay();
void initHX711();
void initLoRa();
void updateDisplay(float weight, int counter, String status);
void sendLoRaPacket(float weight);

// ===================== Setup =====================
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== Émetteur LoRa HX711 ===");
  
  // Initialisation écran OLED
  initDisplay();
  
  // Initialisation HX711
  initHX711();
  
  // Initialisation LoRa
  initLoRa();
  
  Serial.println("Initialisation terminée!");
}

// ===================== Loop =====================
void loop() {
  // Lecture du poids
  if (scale.is_ready()) {
    weight = scale.get_units(10);  // Moyenne de 10 lectures
    if (weight < 0) weight = 0;    // Éviter les valeurs négatives
  }
  
  // Envoi périodique via LoRa
  if (lora_idle && (millis() - lastSendTime >= sendInterval)) {
    lastSendTime = millis();
    packetCounter++;
    
    sendLoRaPacket(weight);
    updateDisplay(weight, packetCounter, "Envoi...");
  }
  
  // Traitement LoRa
  Radio.IrqProcess();
  
  // Mise à jour affichage en attente
  if (lora_idle) {
    updateDisplay(weight, packetCounter, "Pret");
  }
  
  delay(100);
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

// ===================== Initialisation HX711 =====================
void initHX711() {
  Serial.println("Initialisation HX711...");
  display.clear();
  display.drawString(0, 0, "Init HX711...");
  display.display();
  
  scale.begin(HX711_DT_PIN, HX711_SCK_PIN);
  
  // Attendre que le HX711 soit prêt
  int timeout = 50;
  while (!scale.is_ready() && timeout > 0) {
    delay(100);
    timeout--;
  }
  
  if (scale.is_ready()) {
    Serial.println("HX711 prêt!");
    scale.set_scale(CALIBRATION_FACTOR);
    scale.tare();  // Remise à zéro
    Serial.println("Tare effectuée");
  } else {
    Serial.println("ERREUR: HX711 non détecté!");
    display.clear();
    display.drawString(0, 0, "ERREUR HX711!");
    display.display();
  }
}

// ===================== Initialisation LoRa =====================
void initLoRa() {
  Serial.println("Initialisation LoRa...");
  display.clear();
  display.drawString(0, 0, "Init LoRa...");
  display.display();
  
  Mcu.begin(HELTEC_BOARD, SLOW_CLK_TPYE);
  
  RadioEvents.TxDone = OnTxDone;
  RadioEvents.TxTimeout = OnTxTimeout;
  
  Radio.Init(&RadioEvents);
  Radio.SetChannel(RF_FREQUENCY);
  
  Radio.SetTxConfig(
    MODEM_LORA,
    TX_OUTPUT_POWER,
    0,  // FSK deviation (non utilisé en LoRa)
    LORA_BANDWIDTH,
    LORA_SPREADING_FACTOR,
    LORA_CODINGRATE,
    LORA_PREAMBLE_LENGTH,
    LORA_FIX_LENGTH_PAYLOAD_ON,
    true,  // CRC on
    0,     // Freq hopping off
    0,     // Hop period
    LORA_IQ_INVERSION_ON,
    3000   // Timeout TX
  );
  
  Serial.println("LoRa initialisé!");
}

// ===================== Envoi Paquet LoRa =====================
void sendLoRaPacket(float weight) {
  // Format du paquet: "W:123.45;C:001"
  sprintf(txPacket, "W:%.2f;C:%03d", weight, packetCounter);
  
  Serial.printf("Envoi: %s\n", txPacket);
  
  Radio.Send((uint8_t *)txPacket, strlen(txPacket));
  lora_idle = false;
}

// ===================== Mise à jour Affichage =====================
void updateDisplay(float weight, int counter, String status) {
  display.clear();
  
  // Titre
  display.setFont(ArialMT_Plain_10);
  display.drawString(0, 0, "EMETTEUR LoRa HX711");
  display.drawLine(0, 12, 128, 12);
  
  // Poids
  display.setFont(ArialMT_Plain_24);
  char weightStr[16];
  sprintf(weightStr, "%.1f g", weight);
  display.drawString(10, 18, weightStr);
  
  // Infos
  display.setFont(ArialMT_Plain_10);
  char infoStr[32];
  sprintf(infoStr, "Pkt: %d | %s", counter, status.c_str());
  display.drawString(0, 50, infoStr);
  
  display.display();
}

// ===================== Callbacks LoRa =====================
void OnTxDone(void) {
  Serial.println("TX terminé");
  lora_idle = true;
}

void OnTxTimeout(void) {
  Serial.println("TX timeout!");
  Radio.Sleep();
  lora_idle = true;
}
