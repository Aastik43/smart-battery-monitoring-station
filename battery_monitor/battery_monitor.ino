#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <WebServer.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

int iPhoneBattery = -1;
int caseBattery = -1;
int iPadBattery = -1;
int macBookBattery = -1;


Adafruit_SSD1306 display(128, 64, &Wire, -1);
WebServer server(80);
static BLEAdvertisedDevice* targetDevice = nullptr;

// Scanner finds a device and gives it to onResult
class MyAdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks{
  void onResult(BLEAdvertisedDevice advertisedDevice){

    if(advertisedDevice.getName().indexOf("X20") != -1){
      targetDevice = new BLEAdvertisedDevice(advertisedDevice);
      BLEDevice::getScan()->stop();
    }
  }
};
// subscribe to updates method
static void notifyCallback(BLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify){
    if(length == 13 && pData[5] == 0x01 && pData[6] == 0x03){
      caseBattery = pData[11];
    }
}
void setup() {
  Serial.begin(115200);

  // Initialize BLE radio
  BLEDevice::init("");
  BLEScan* pBLEScan = BLEDevice::getScan();
  pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
  pBLEScan->setActiveScan(true);
  pBLEScan->start(10, false);
  //get battery information from X20
  if(targetDevice != nullptr){
    Serial.println("Found X20!");
    //create BLE client
    BLEClient* client = BLEDevice::createClient();
    client->connect(targetDevice);
    // Retrieve custom BLE service
    BLERemoteService* service = client->getService("0173F5DA-0000-1000-8000-00805F9B34FB");
    if(service != nullptr){
      Serial.println("Found service!");
      BLERemoteCharacteristic* writeChar = service->getCharacteristic("7777");
      BLERemoteCharacteristic* readChar = service->getCharacteristic("8888");

      // Request battery information using characteristic 7777
      if(writeChar != nullptr && readChar != nullptr){
        readChar->registerForNotify(notifyCallback);
        uint8_t cmd[] = {0x08, 0xEE, 0x00, 0x00, 0x00, 0x01, 0x03, 0x0A, 0x00, 0x04};
        writeChar->writeValue(cmd, sizeof(cmd), false);
      }
    }
  }
  // Initialize OLED
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Connect to WiFi
  const char* ssid = "YOUR_WIFI_NAME";
  const char* password = "YOUR_WIFI_PASSWORD";

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  // Verify WiFi connection
  while (WiFi.status() != WL_CONNECTED) {
    Serial.println("Connecting...");
    delay(500);
  }

  Serial.println("Connected!");
  Serial.println(WiFi.localIP());

  // Initialize web server
  server.on("/battery", HTTP_GET, handleBattery);
  server.begin();
}



void loop() {
  server.handleClient();

  display.clearDisplay();
  display.setCursor(0, 0);

  showBattery("iPhone", iPhoneBattery);
  showBattery("X20", caseBattery);
  showBattery("iPad", iPadBattery);
  showBattery("MacBook", macBookBattery);

  display.display();
  delay(1000);
}

void showBattery(String deviceName, int battery) {
  if (battery == -1) {
    display.println(deviceName + ": N/A");
  }
  else if (deviceName != "X20"){
    display.println(deviceName + ": " + battery + "%");
  }
  else{
    display.println(deviceName + ": " + battery + "bars/5bars");
  }
}

void handleBattery() {
  String deviceName = server.arg("device");
  String batteryText = server.arg("level");
  //ensure battery is all integers before converting
  if(batteryText.length() > 3 || batteryText.length() == 0){
    server.send(400, "text/plain", "Invalid Battery Percent");
      return;
  }
  for(int i = 0; i < batteryText.length(); i++){
    if(!isDigit(batteryText[i])){
      server.send(400, "text/plain", "Invalid Battery Percent");
      return;
    }
  }
  int battery = batteryText.toInt();



  //check if battry & devicename are valid
  if(battery < 0 || battery > 100){
    server.send(400, "text/plain", "Invalid Battery Percent");
    return;
  }
  if(deviceName != "iPhone" && deviceName != "iPad" && deviceName != "MacBook"){
    server.send(400, "text/plain", "Invalid Device Name");
    return;
  }

  // Update battery percentage
  if (deviceName == "iPhone") {
    iPhoneBattery = battery;
  }
  else if (deviceName == "iPad") {
    iPadBattery = battery;
  }
  else if (deviceName == "MacBook") {
    macBookBattery = battery;
  }
  


  server.send(200, "text/plain", "Battery updated successfully!");

}
