#include <bluefruit.h>

BLEClientUart clientUart;   // Client for Nordic UART Service

void scan_callback(ble_gap_evt_adv_report_t* report);
void central_connect_callback(uint16_t conn_handle);
void central_disconnect_callback(uint16_t conn_handle, uint8_t reason);
void bleuart_rx_callback(BLEClientUart& uart);

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); }

  // Central-only: periph=0, central=1
  Bluefruit.begin(0, 1);
  Bluefruit.setName("nRF52-Central");

  clientUart.begin();
  clientUart.setRxCallback(bleuart_rx_callback);

  Bluefruit.Scanner.setRxCallback(scan_callback);
  Bluefruit.Scanner.filterUuid(BLEUART_UUID_SERVICE);   // look for UART service
  Bluefruit.Scanner.restartOnDisconnect(true);
  Bluefruit.Scanner.setInterval(160, 80);               // units are 0.625 ms internally
  Bluefruit.Scanner.useActiveScan(true);
  Bluefruit.Scanner.start(0);                            // scan forever

  Bluefruit.Central.setConnectCallback(central_connect_callback);
  Bluefruit.Central.setDisconnectCallback(central_disconnect_callback);

  Serial.println("Scanning for BLE UART peripherals...");
}

void loop() {
  // Send anything typed in Serial to the connected peripheral
  if (Bluefruit.connected() && Serial.available()) {
    String s = Serial.readStringUntil('\n');
    if (s.length()) clientUart.write((uint8_t*)s.c_str(), s.length());
  }
}

void scan_callback(ble_gap_evt_adv_report_t* report) {
  // Attempt connection to the first advertiser with UART service
  Bluefruit.Central.connect(report);
}

void central_connect_callback(uint16_t conn_handle) {
  Serial.println("Connected. Discovering UART service...");
  if (!clientUart.discover(conn_handle)) {
    Serial.println("UART discovery failed, disconnecting");
    Bluefruit.disconnect(conn_handle);          // <-- FIXED LINE
    return;
  }
  clientUart.enableTXD();                       // enable notifications from peripheral
  Serial.println("UART ready. Type in Serial to send.");
}

void central_disconnect_callback(uint16_t, uint8_t) {
  Serial.println("Disconnected. Resuming scan...");
  Bluefruit.Scanner.start(0);
}

void bleuart_rx_callback(BLEClientUart& uart) {
  char buf[128];
  while (uart.available()) {
    int n = uart.read((uint8_t*)buf, sizeof(buf)-1);
    if (n <= 0) break;
    buf[n] = 0;
    Serial.print("[Peripheral] ");
    Serial.print(buf);
  }
}
