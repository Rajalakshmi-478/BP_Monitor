#include "BLEDevice.h"
#include <WiFi.h>
#include <WiFiUdp.h>
// #include <HTTPClient.h>
#include <ArduinoJson.h>

#define BOOT_MODE_PIN 21

// Define the BLE UUIDs
static BLEUUID serviceUUID("00001810-0000-1000-8000-00805f9b34fb");
static BLEUUID charUUID("00002A35-0000-1000-8000-00805f9b34fb");

// WiFi Configuration
const char* ssid = "Office_Access";  // WiFi SSID
const char* password ="DB_Oysterr@2024";  // WiFi password
// const char* serverUrl ="https://41qpk8kn-3000.inc1.devtunnels.ms/api/user/putdetails";  // API endpoint
const char* udpAddress ="192.168.0.104"; // The IP address of the receiving device (e.g., a server or another device)
const int udpPort = 12345; // UDP port to send data to

WiFiUDP udp;

// WiFiClient client;
String jsonString;

struct Data {
    uint8_t flag1;
    uint16_t syst;
    uint16_t diast;
    uint16_t arter;
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minu;
    uint8_t sec;
    uint16_t puls;
    uint8_t user;
    uint16_t flag2;
};

// Declare global variables for current and previous data
Data currentData;
Data previousData;

// Variable to store the last JSON data
String lastJsonData = "";

static boolean doConnect = false;
static boolean connected = false;
static boolean doScan = false;
static BLERemoteCharacteristic* pRemoteCharacteristic;
static BLEAdvertisedDevice* myDevice;

static void notifyCallback(
  BLERemoteCharacteristic* pBLERemoteCharacteristic,
  uint8_t* pData,
  size_t length,
  bool isNotify) {
    // Decode the data from BLE characteristic
    currentData.flag1 = pData[0];
    currentData.syst  = pData[2] * 256 + pData[1];
    currentData.diast = pData[4] * 256 + pData[3];
    currentData.arter = pData[6] * 256 + pData[5];
    currentData.year  = pData[8] * 256 + pData[7];
    currentData.month = pData[9];
    currentData.day   = pData[10];
    currentData.hour  = pData[11];
    currentData.minu  = pData[12];
    currentData.sec   = pData[13];
    currentData.puls  = pData[15] * 256 + pData[14];
    currentData.user  = pData[16];
    currentData.flag2 = pData[18] * 256 + pData[17];

    // Check if data has changed
    if (memcmp(&currentData, &previousData, sizeof(Data)) != 0) {
    Serial.println("Data has changed.");

    // Create a JsonArray to hold the devices' JSON objects
    StaticJsonDocument<256> jsonDoc;
    JsonArray jsonArray = jsonDoc.createNestedArray(); // Create an array inside the document

    // Generate JSON data for the current device
    JsonObject deviceData = jsonArray.createNestedObject(); // Add a new object to the array
    deviceData["Device"] = "Device-1";
    deviceData["flag1"] = currentData.flag1;
    deviceData["syst"]  = currentData.syst;
    deviceData["diast"] = currentData.diast;
    deviceData["arter"] = currentData.arter;
    deviceData["year"]  = currentData.year;
    deviceData["month"] = currentData.month;
    deviceData["day"]   = currentData.day;
    deviceData["hour"]  = currentData.hour;
    deviceData["minu"]  = currentData.minu;
    deviceData["sec"]   = currentData.sec;
    deviceData["puls"]  = currentData.puls;
    deviceData["user"]  = currentData.user;
    deviceData["flag2"] = currentData.flag2;
        // Serialize JSON to string
        String jsonString;
         serializeJson(jsonArray, jsonString);

        // Store the JSON string in the global variable
        lastJsonData = jsonString;

        // Print the last JSON data
        Serial.println("Last JSON Data:");
        Serial.println(lastJsonData);
        delay(1000);

       if (WiFi.status() == WL_CONNECTED) {
            udp.beginPacket(udpAddress, udpPort);
            udp.print(lastJsonData);
            udp.endPacket();
            Serial.println("Data sent via UDP.");
        } else {
            Serial.println("WiFi not connected. Reconnecting...");
            WiFi.begin(ssid, password);
            while (WiFi.status() != WL_CONNECTED) {
                delay(1000);
                Serial.println("Reconnecting to WiFi...");
            }
            Serial.println("WiFi reconnected.");
        }

        previousData = currentData; // Update previous data for next comparison
    }

    
}

class MyClientCallback : public BLEClientCallbacks {
  void onConnect(BLEClient* pclient) {}

  void onDisconnect(BLEClient* pclient) {
    connected = false;
    Serial.println("onDisconnect");
  }
};

bool connectToServer() {
    Serial.print("Forming a connection to ");
    Serial.println(myDevice->getAddress().toString().c_str());
    
    BLEClient*  pClient  = BLEDevice::createClient();
    Serial.println(" - Created client");

    pClient->setClientCallbacks(new MyClientCallback());

    // Connect to the remote BLE Server.
    pClient->connect(myDevice);  
    Serial.println(" - Connected to server");
    pClient->setMTU(517); // Set client to request maximum MTU from server (default is 23 otherwise)
  
    // Obtain a reference to the service we are after in the remote BLE server.
    BLERemoteService* pRemoteService = pClient->getService(serviceUUID);
    if (pRemoteService == nullptr) {
      Serial.print("Failed to find our service UUID: ");
      Serial.println(serviceUUID.toString().c_str());
      pClient->disconnect();
      return false;
    }
    Serial.println(" - Found our service");

    // Obtain a reference to the characteristic in the service of the remote BLE server.
    pRemoteCharacteristic = pRemoteService->getCharacteristic(charUUID);
    if (pRemoteCharacteristic == nullptr) {
      Serial.print("Failed to find our characteristic UUID: ");
      Serial.println(charUUID.toString().c_str());
      pClient->disconnect();
      return false;
    }
    Serial.println(" - Found our characteristic");

    // Register for notifications
    if (pRemoteCharacteristic->canNotify()) {
      pRemoteCharacteristic->registerForNotify(notifyCallback);
    }

    // Enable Indication if possible
    if (pRemoteCharacteristic->canIndicate()) {
      pRemoteCharacteristic->registerForNotify(notifyCallback);
      Serial.println(" - Registered Callback"); 
      const uint8_t indicationOn[] = {0x2, 0x0};
      pRemoteCharacteristic->getDescriptor(BLEUUID((uint16_t)0x2902))->writeValue((uint8_t*)indicationOn, 2, true);
      Serial.println(" - Enabled Indication");    
    }

    connected = true;
    return true;
}

class MyAdvertisedDeviceCallbacks: public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice advertisedDevice) {
    Serial.print("BLE Advertised Device found: ");
    Serial.println(advertisedDevice.toString().c_str());

    if (advertisedDevice.haveServiceUUID() && advertisedDevice.isAdvertisingService(serviceUUID)) {
      BLEDevice::getScan()->stop();
      myDevice = new BLEAdvertisedDevice(advertisedDevice);
      doConnect = true;
      doScan = true;
    }
  }
};

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_MODE_PIN, INPUT_PULLUP);
  digitalWrite(BOOT_MODE_PIN, LOW);
  Serial.println("Starting Arduino BLE Client application...");
  BLEDevice::init("");

  // Connect to WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }
  Serial.println("Connected to WiFi!");

  BLEScan* pBLEScan = BLEDevice::getScan();
  pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
  pBLEScan->setInterval(1349);
  pBLEScan->setWindow(449);
  pBLEScan->setActiveScan(true);
  pBLEScan->start(2, false);
}

void loop() {
  if (digitalRead(BOOT_MODE_PIN) == LOW) {
    Serial.println("BOOT button pressed. Restarting...");
    delay(100); // Small debounce
    ESP.restart(); // Reset the ESP32
  }
  // If the flag "doConnect" is true then we have scanned for and found the desired
  // BLE Server with which we wish to connect.  Now we connect to it.
  if (doConnect == true) {
    if (connectToServer()) {
      Serial.println("We are now connected to the BLE Server.");
    } else {
      Serial.println("Failed to connect to the server.");
    }
    doConnect = false;
  }

  // If connected to the BLE server, we process data
  if (connected) {
    // Code to interact with BLE characteristic
    delay(1000);  // Adjust as necessary for polling frequency
  }

  delay(1000);  // Delay between loop iterations
}
