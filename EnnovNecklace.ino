/*
 * ============================================================
 *  ENNOV NECKLACE - Έξυπνο Κολιέ Προσωπικής Ασφάλειας
 * ============================================================
 *  Μικροελεγκτής: Seeed XIAO ESP32-S3 Plus (συμβατός με Arduino)
 *  Αισθητήρας:    Μηχανικός διακόπτης αφής (tactile latching switch 12x12mm)
 *  Επικοινωνία:   Bluetooth Low Energy (BLE)
 *
 *  Λειτουργία:
 *  Όταν ο χρήστης ενεργοποιεί το κρυφό κουμπί του κολιέ, ο
 *  μικροελεγκτής ανιχνεύει την αλλαγή κατάστασης και στέλνει
 *  το σήμα "SOS" μέσω BLE στη συνοδευτική εφαρμογή του κινητού.
 *  Η εφαρμογή στη συνέχεια εντοπίζει τη θέση GPS και αποστέλλει
 *  μήνυμα έκτακτης ανάγκης στις προκαθορισμένες επαφές.
 *
 *  Επειδή ο διακόπτης είναι τύπου "latching" (μένει στη θέση
 *  του), ο κώδικας ανιχνεύει ΚΑΘΕ αλλαγή κατάστασης (on->off
 *  και off->on) ως ενεργοποίηση SOS.
 * ============================================================
 */

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// --- Ρυθμίσεις ακροδεκτών (pins) ---
#define BUTTON_PIN  D1            // Το κουμπί συνδέεται στο D1 και στο GND
#define LED_PIN     LED_BUILTIN   // Ενσωματωμένο LED για οπτική επιβεβαίωση

// --- Μοναδικά αναγνωριστικά BLE (πρέπει να ταιριάζουν με την εφαρμογή) ---
#define SERVICE_UUID        "12345678-1234-1234-1234-123456789abc"
#define CHARACTERISTIC_UUID "abcd1234-5678-90ab-cdef-1234567890ab"

BLECharacteristic *pCharacteristic;
bool deviceConnected = false;
int  lastButtonState = -1;

// --- Διαχείριση σύνδεσης/αποσύνδεσης BLE ---
class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    deviceConnected = true;
  }
  void onDisconnect(BLEServer* pServer) {
    deviceConnected = false;
    BLEDevice::startAdvertising();   // Επανεκκίνηση advertising για νέα σύνδεση
  }
};

void setup() {
  // Ρύθμιση ακροδεκτών
  pinMode(BUTTON_PIN, INPUT_PULLUP);   // Εσωτερική pull-up (χωρίς εξωτερική αντίσταση)
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);         // LED σβηστό (αντίστροφη λογική στο XIAO)

  Serial.begin(115200);

  // --- Αρχικοποίηση BLE ---
  BLEDevice::init("Ennov Necklace");           // Όνομα που εμφανίζεται στο κινητό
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

  // Ανίχνευση αλλαγής κατάστασης (latching switch)
  if (currentState != lastButtonState) {
    lastButtonState = currentState;
    delay(50);   // debounce - αποφυγή ψευδών ενεργοποιήσεων

    Serial.println("SOS ενεργοποιήθηκε!");

    // Αποστολή σήματος SOS μέσω BLE (αν υπάρχει συνδεδεμένο κινητό)
    if (deviceConnected) {
      pCharacteristic->setValue("SOS");
      pCharacteristic->notify();
      Serial.println("Σήμα SOS στάλθηκε μέσω Bluetooth.");
    } else {
      Serial.println("Δεν υπάρχει συνδεδεμένο κινητό.");
    }

    // Οπτική επιβεβαίωση: αναβοσβήνει το LED 3 φορές
    for (int i = 0; i < 3; i++) {
      digitalWrite(LED_PIN, LOW);   delay(150);
      digitalWrite(LED_PIN, HIGH);  delay(150);
    }
  }

  delay(20);
}
