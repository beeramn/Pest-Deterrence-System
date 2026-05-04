#include <SPI.h>
#include <SD.h>

const int chipSelect = 53;

void setup() {
  Serial.begin(115200);
  delay(1000); // allow Serial to connect
  Serial.println("SD diagnostic starting...");

  // Keep SPI master enabled
  pinMode(10, OUTPUT);
  digitalWrite(10, HIGH);

  pinMode(chipSelect, OUTPUT);
  digitalWrite(chipSelect, HIGH);

  SPI.begin();

  Serial.print("Trying SD.begin(");
  Serial.print(chipSelect);
  Serial.println(") ...");

  if (SD.begin(chipSelect)) {
    Serial.println("SD initialized successfully!");
    listRoot();
  } else {
    Serial.println("SD initialization FAILED.");
    Serial.println("Possible causes:");
    Serial.println("- Wrong wiring (MISO/MOSI/SCK/CS)");
    Serial.println("- Card not formatted FAT16/FAT32 (exFAT won't work)");
    Serial.println("- Module missing regulator or level shifter");
    Serial.println("- CS pin not set as OUTPUT before SD.begin()");
    Serial.println("- Card is bad or contacts poor");
    blinkError();
  }
}

void loop() {}

void listRoot() {
  File root = SD.open("/");
  if (!root || !root.isDirectory()) {
    Serial.println("Failed to open root directory.");
    return;
  }

  Serial.println("Root directory contents:");
  File entry = root.openNextFile();
  while (entry) {
    Serial.print("  ");
    Serial.print(entry.name());
    if (entry.isDirectory()) {
      Serial.println(" <DIR>");
    } else {
      Serial.print("    ");
      Serial.print(entry.size(), DEC);
      Serial.println(" bytes");
    }
    entry.close();
    entry = root.openNextFile();
  }
  root.close();
}

void blinkError() {
  pinMode(LED_BUILTIN, OUTPUT);
  while (true) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(200);
    digitalWrite(LED_BUILTIN, LOW);
    delay(200);
  }
}
