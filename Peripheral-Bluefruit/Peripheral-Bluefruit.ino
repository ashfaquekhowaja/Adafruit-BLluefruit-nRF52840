#include <bluefruit.h>

BLEDis   bledis;          // Device Information Service (optional)
BLEUart  bleuart;         // Nordic UART Service

void startAdv();
void connect_callback(uint16_t conn_handle);
void disconnect_callback(uint16_t conn_handle, uint8_t reason);

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); }

  Bluefruit.begin();                 // Peripheral-only is fine
  Bluefruit.setName("nRF52-Peripheral");
  Bluefruit.setTxPower(4);

  Bluefruit.Periph.setConnectCallback(connect_callback);
  Bluefruit.Periph.setDisconnectCallback(disconnect_callback);

  bledis.setManufacturer("YourLab");
  bledis.setModel("nRF52840");
  bledis.begin();

  bleuart.begin();                   // Start NUS

  startAdv();
  Serial.println("Peripheral advertising BLE UART");
}

void loop() {
  // Read bytes sent from Central
  if (bleuart.available()) {
    char buf[128];
    int n = bleuart.read((uint8_t*)buf, sizeof(buf)-1);
    if (n > 0) {
      buf[n] = 0;
      Serial.print("[Central->Me] ");
      Serial.println(buf);

      // Echo back
      bleuart.print("Echo: ");
      bleuart.write((uint8_t*)buf, n);
    }
  }

  // (Optional) Heartbeat every 5s if connected
  static uint32_t last = 0;
  if (Bluefruit.connected() && (millis() - last > 5000)) {
    last = millis();
    bleuart.printf("Ping %lus\n", millis()/1000);
  }
}

void startAdv() {
  Bluefruit.Advertising.stop();
  Bluefruit.Advertising.clearData();
  Bluefruit.ScanResponse.clearData();

  Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
  Bluefruit.Advertising.addTxPower();
  Bluefruit.Advertising.addService(bleuart);
  Bluefruit.ScanResponse.addName();

  Bluefruit.Advertising.restartOnDisconnect(true);
  Bluefruit.Advertising.setInterval(32, 244);
  Bluefruit.Advertising.setFastTimeout(30);
  Bluefruit.Advertising.start(0);  // forever
}

void connect_callback(uint16_t conn_handle) {
  (void) conn_handle;
  Serial.println("Central connected");
}

void disconnect_callback(uint16_t conn_handle, uint8_t reason) {
  (void) conn_handle; (void) reason;
  Serial.println("Central disconnected");
}
