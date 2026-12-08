#include <SoftwareSerial.h>
#include <TinyGPSPlus.h>

// SoftwareSerial(RX, TX)
SoftwareSerial gpsSerial(4, 3);   // Nano D4 <- GPS TX, Nano D3 -> GPS RX
SoftwareSerial simSerial(7, 8);   // Nano D7 <- SIM900A TX, Nano D8 -> SIM900A RX

TinyGPSPlus gps;

const byte TRIG_PIN = 9;
const byte ECHO_PIN = 10;
const byte BUZZER_PIN = 5;
const byte VIBRATION_PIN = 6;  // मोटर थेट जोडू नका; transistor/driver वापरा
const byte LED_PIN = 11;

const int ALERT_DISTANCE_CM = 100;
const char PHONE_NUMBER[] = "+91XXXXXXXXXX";  // इथे तुमचा नंबर लिहा

unsigned long lastAlertTime = 0;
const unsigned long ALERT_INTERVAL_MS = 30000; // पुन्हा SMS पाठवण्यातील अंतर

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(VIBRATION_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  digitalWrite(TRIG_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(VIBRATION_PIN, LOW);
  digitalWrite(LED_PIN, LOW);

  Serial.begin(9600);
  gpsSerial.begin(9600);
  simSerial.begin(9600);

  delay(3000);
  Serial.println(F("Blind stick system started."));
}

void loop() {
  readGPS();

  long distance = readDistanceCm();

  if (distance > 0 && distance <= ALERT_DISTANCE_CM) {
    digitalWrite(LED_PIN, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
    digitalWrite(VIBRATION_PIN, HIGH);
  } else {
    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
    digitalWrite(VIBRATION_PIN, LOW);
  }

  // अडथळा जवळ असल्यास ठराविक अंतराने SMS पाठवा
  if (distance > 0 && distance <= ALERT_DISTANCE_CM &&
      millis() - lastAlertTime >= ALERT_INTERVAL_MS) {
    lastAlertTime = millis();
    sendLocationSMS();
  }

  delay(100);
}

void readGPS() {
  gpsSerial.listen();

  // उपलब्ध GPS data वाचा
  unsigned long start = millis();
  while (millis() - start < 50) {
    while (gpsSerial.available()) {
      gps.encode(gpsSerial.read());
    }
  }
}

long readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(3);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000UL);
  if (duration == 0) return -1;

  return (long)(duration * 0.0343 / 2.0);
}

void sendLocationSMS() {
  String message = "Blind stick alert.";

  if (gps.location.isValid()) {
    message += " Location: https://maps.google.com/?q=";
    message += String(gps.location.lat(), 6);
    message += ",";
    message += String(gps.location.lng(), 6);
  } else {
    message += " GPS location not available yet.";
  }

  simSerial.listen();
  delay(200);

  sendAT("AT", 1000);
  sendAT("AT+CMGF=1", 1000);  // SMS text mode

  simSerial.print("AT+CMGS=\"");
  simSerial.print(PHONE_NUMBER);
  simSerial.println("\"");
  delay(1000);

  simSerial.print(message);
  delay(500);
  simSerial.write(26);        // Ctrl+Z: SMS पाठवा
  delay(5000);

  // पुढील GPS वाचनासाठी पुन्हा GPS serial सुरू करा
  gpsSerial.listen();
}

void sendAT(const char *command, unsigned long waitMs) {
  simSerial.println(command);
  delay(waitMs);

  while (simSerial.available()) {
    Serial.write(simSerial.read()); // तपासणीसाठी Serial Monitor वर उत्तर
  }
}
