
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#define BUTTON_PIN  D1            // Το κουμπί συνδέεται στο D1 και στο GND
#define LED_PIN     LED_BUILTIN   // Ενσωματωμένο LED για οπτική επιβεβαίωση


#define SERVICE_UUID        "12345678-1234-1234-1234-123456789abc"
#define CHARACTERISTIC_UUID "abcd1234-5678-90ab-cdef-1234567890ab"

BLECharacteristic *pCharacteristic;
bool deviceConnected = false;
int  lastButtonState = -1;


class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    deviceConnected = true;
  }
  void onDisconnect(BLEServer* pServer) {
    deviceConnected = false;
    BLEDevice::startAdvertising();   
  }
};

void setup() {

  pinMode(BUTTON_PIN, INPUT_PULLUP);   
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);        
  Serial.begin(115200);

 
  BLEDevice::init("Ennov Necklace");         
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new ServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);
  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_NOTIFY
                    );
  pCharacteristic->addDescriptor(new BLE2902());

  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  BLEDevice::startAdvertising();

  Serial.println("Ennov Necklace - Ready. Advertising started.");

  lastButtonState = digitalRead(BUTTON_PIN);
}

void loop() {
  int currentState = digitalRead(BUTTON_PIN);

 
  if (currentState != lastButtonState) {
    lastButtonState = currentState;
    delay(50);   

    Serial.println("SOS ενεργοποιήθηκε!");

    
    if (deviceConnected) {
      pCharacteristic->setValue("SOS");
      pCharacteristic->notify();
      Serial.println("Σήμα SOS στάλθηκε μέσω Bluetooth.");
    } else {
      Serial.println("Δεν υπάρχει συνδεδεμένο κινητό.");
    }

    
    for (int i = 0; i < 3; i++) {
      digitalWrite(LED_PIN, LOW);   delay(150);
      digitalWrite(LED_PIN, HIGH);  delay(150);
    }
  }

  delay(20);
}
