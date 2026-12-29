#include <Arduino.h>

// Check if USB CDC is enabled on boot
#if !ARDUINO_USB_CDC_ON_BOOT
#error "Set Tools > USB CDC ON BOOT > Enabled"
#endif

// Check if Zigbee mode is set to ZCZR (coordinator/router)
#ifndef ZIGBEE_MODE_ZCZR
#error "Set Tools > Zigbee mode to Zigbee ZCZR (coordinator/router)"
#endif

#include "Zigbee.h" // For Zigbee communication
#include <Preferences.h> // For storing relay states in flash

const int CHANNELS = 5; // Number of relays and switches on the board

// Pin definitions for relays and switches
int relayPins[CHANNELS] = {D0, D1, D2, D3, D4};
int switchPins[CHANNELS] = {D5, D7, D8, D9, D10};

int lastSwitch[CHANNELS]; // Last known state of each wall switch
bool wasConnected = false; // Tracks if Zigbee was previously connected

// Preferences object for storing relay states in flash memory
Preferences memory;
const char* names[CHANNELS] = {"relay1", "relay2", "relay3", "relay4", "relay5"};
bool relayOn[CHANNELS];
bool savedOn[CHANNELS];
unsigned long lastChange = 0;

const int ZERO_CROSS_PIN = D6; // Pin for zero-cross detection (Turns on the relay when AC waveform crosses ZERO)
const unsigned long HALF_WAVE = 10000; // Half of the AC waveform period in microseconds (for 50Hz AC, it's 10ms)
const unsigned long RELAY_ON_TIME = 6000; // Time the relay contact takes to close
const unsigned long RELAY_OFF_TIME = 4000; // Time the relay contact takes to open
volatile unsigned long lastZero = 0; // Timestamp of the last zero-cross event

// Zigbee endpoints for each relay
ZigbeePowerOutlet outlets[CHANNELS] = {
  ZigbeePowerOutlet(1),
  ZigbeePowerOutlet(2),
  ZigbeePowerOutlet(3),
  ZigbeePowerOutlet(4),
  ZigbeePowerOutlet(5)
};

// Interrupt service routine for zero-cross detection
void IRAM_ATTR zeroCross() {
  unsigned long now = micros();
  if (now - lastZero > 15000) lastZero = now;
}

// Checks if mains power is present by verifying the last zero-cross timestamp
bool mainsFound() {
  unsigned long zero = lastZero;
  return zero != 0 && micros() - zero < 100000;
}

// Waits for the next zero-cross event before turning the relay on or off
void waitForZeroCross(bool on) {
  if (!mainsFound()) return;

  unsigned long relayTime = on ? RELAY_ON_TIME : RELAY_OFF_TIME;
  unsigned long zero = lastZero;
  unsigned long moveTime = micros() - zero + relayTime;
  delayMicroseconds(HALF_WAVE - moveTime % HALF_WAVE);
}

// Switches a relay at the zero cross
void setRelay(int i, bool on){
  if (on == relayOn[i]) return;

  relayOn[i] = on;
  waitForZeroCross(on);
  digitalWrite(relayPins[i], relayOn[i]);
  lastChange = millis();
  Serial.printf("Relay %d is %s\n", i + 1, on ? "ON" : "OFF");
}

// Functions to control each relay individually
void relay1(bool on){
  setRelay(0, on);
}
void relay2(bool on){
  setRelay(1, on);
}
void relay3(bool on){
  setRelay(2, on);
}
void relay4(bool on){
  setRelay(3, on);
}
void relay5(bool on){
  setRelay(4, on);
}

// Toggles the state of a relay and notifies the Zigbee app
void toggle(int i){
  bool isOn = outlets[i].getPowerOutletState();
  outlets[i].setState(!isOn);
  tellApp(i);
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0); // Disable timeout for serial transmission

  memory.begin("switches", false); // Open preferences storage with namespace "switches" and read-only to be false

  // Initialize relay pins to LOW and set them as OUTPUT
  for (int i = 0; i < CHANNELS; i++) {
    digitalWrite(relayPins[i], LOW);
    pinMode(relayPins[i], OUTPUT);
  }

  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(ZERO_CROSS_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(ZERO_CROSS_PIN), zeroCross, FALLING);
  delay(50);

  for (int i = 0; i < CHANNELS; i++) {
    savedOn[i] = memory.getBool(names[i], false);
    setRelay(i, savedOn[i]);
    pinMode(switchPins[i], INPUT_PULLUP);
    delay(5);
    lastSwitch[i] = digitalRead(switchPins[i]);
  }
  pinMode(BOOT_PIN, INPUT_PULLUP);

  // Use the external antenna
  pinMode(WIFI_ENABLE, OUTPUT);
  digitalWrite(WIFI_ENABLE, LOW);
  delay(100);
  pinMode(WIFI_ANT_CONFIG, OUTPUT);
  digitalWrite(WIFI_ANT_CONFIG, HIGH);

  // Set up Zigbee endpoints for each relay
  outlets[0].onPowerOutletChange(relay1);
  outlets[1].onPowerOutletChange(relay2);
  outlets[2].onPowerOutletChange(relay3);
  outlets[3].onPowerOutletChange(relay4);
  outlets[4].onPowerOutletChange(relay5);

  // Set manufacturer and model for each outlet and add them to the Zigbee network
  for (int i = 0; i < CHANNELS; i++) {
    outlets[i].setManufacturerAndModel("Prathamesh Prabhakar", "5-Node-Smart-Switch-Module");
    Zigbee.addEndpoint(&outlets[i]);
  }

  Zigbee.setTimeout(5000);
  Zigbee.begin(ZIGBEE_ROUTER);

  for (int i = 0; i < CHANNELS; i++) {
    outlets[i].setState(relayOn[i]);
  }
}

void loop() {
  checkWallSwitches();
  checkKeyboard();
  checkConnection();
  checkPairingButton();
  saveRelays();
  digitalWrite(LED_BUILTIN, mainsFound() ? LOW : HIGH);
  delay(5);
}

// Saves the current state of the relays to flash memory if there has been a change
void saveRelays() {
  if (millis() - lastChange < 1000) return;

  for (int i = 0; i < CHANNELS; i++) {
    if (savedOn[i] != relayOn[i]) {
      savedOn[i] = relayOn[i];
      memory.putBool(names[i], savedOn[i]);
    }
  }
}

// Checks the state of wall switches and toggles the corresponding relay if a change is detected
void checkWallSwitches() {
  for (int i = 0; i < CHANNELS; i++) {
    int now = digitalRead(switchPins[i]);

    if (now != lastSwitch[i]) {
      delay(30);
      if (digitalRead(switchPins[i]) == now) {
        lastSwitch[i] = now;
        toggle(i);
      }
    }
  }
}

// Checks for keyboard input from the serial monitor and toggles the corresponding relay if a valid key is pressed
void checkKeyboard() {
  if (Serial.available()) {
    char key = Serial.read();
    if (key >= '1' && key <= '5') {
      toggle(key - '1');
    }
  }
}

// Checks the Zigbee connection status and reports the state of each relay to the app if a connection is established
void checkConnection() {
  bool connected = Zigbee.connected();
  if (connected && !wasConnected) {
    Serial.println("Zigbee connected");
    for (int i = 0; i < CHANNELS; i++) {
      tellApp(i);
    }
  }
  wasConnected = connected;
}

// Checks if the pairing button is pressed for 3 seconds and performs a factory reset of the Zigbee network if it is
void checkPairingButton() {
  if (digitalRead(BOOT_PIN) == LOW) {
    delay(3000);
    if (digitalRead(BOOT_PIN) == LOW) {
      Serial.println("Forgetting the Zigbee network");
      Zigbee.factoryReset();
    }
  }
}

// Prepares the reporting information for a given relay endpoint and updates the reporting info if necessary
bool prepareReport(int i) {
  esp_zb_zcl_attr_location_info_t where = {};
  where.endpoint_id = i + 1;
  where.cluster_id = ESP_ZB_ZCL_CLUSTER_ID_ON_OFF;
  where.cluster_role = ESP_ZB_ZCL_CLUSTER_SERVER_ROLE;
  where.manuf_code = ESP_ZB_ZCL_ATTR_NON_MANUFACTURER_SPECIFIC;
  where.attr_id = ESP_ZB_ZCL_ATTR_ON_OFF_ON_OFF_ID;

  if (esp_zb_zcl_find_reporting_info(where) != nullptr) return true;

  esp_zb_zcl_reporting_info_t card = {};
  card.direction = ESP_ZB_ZCL_CMD_DIRECTION_TO_SRV;
  card.ep = i + 1;
  card.cluster_id = ESP_ZB_ZCL_CLUSTER_ID_ON_OFF;
  card.cluster_role = ESP_ZB_ZCL_CLUSTER_SERVER_ROLE;
  card.attr_id = ESP_ZB_ZCL_ATTR_ON_OFF_ON_OFF_ID;
  card.manuf_code = ESP_ZB_ZCL_ATTR_NON_MANUFACTURER_SPECIFIC;
  card.dst.short_addr = 0;
  card.dst.endpoint = 1;
  card.dst.profile_id = ESP_ZB_AF_HA_PROFILE_ID;
  return esp_zb_zcl_update_reporting_info(&card) == ESP_OK;
}

void tellApp(int i) {
  if (!Zigbee.connected()) return;

  esp_zb_zcl_report_attr_cmd_t msg = {};
  msg.address_mode = ESP_ZB_APS_ADDR_MODE_16_ENDP_PRESENT;
  msg.zcl_basic_cmd.dst_addr_u.addr_short = 0;
  msg.zcl_basic_cmd.dst_endpoint = 1;
  msg.zcl_basic_cmd.src_endpoint = i + 1;
  msg.clusterID = ESP_ZB_ZCL_CLUSTER_ID_ON_OFF;
  msg.attributeID = ESP_ZB_ZCL_ATTR_ON_OFF_ON_OFF_ID;
  msg.direction = ESP_ZB_ZCL_CMD_DIRECTION_TO_CLI;

  esp_zb_lock_acquire(portMAX_DELAY);
  bool ready = prepareReport(i);
  if (ready) esp_zb_zcl_report_attr_cmd_req(&msg);
  esp_zb_lock_release();

  if (!ready) Serial.printf("Could not report relay %d\n", i + 1);
}