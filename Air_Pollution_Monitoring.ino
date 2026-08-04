#include <SoftwareSerial.h>
#include <LiquidCrystal.h>

#define DEBUG true

SoftwareSerial esp8266(9, 10);

const int sensorPin = A0;
const int ledPin = 8;

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

const int thresholdValue = 500;

unsigned long lastReadTime = 0;
const unsigned long sampleInterval = 5000;

String sendData(String command, const int timeout, boolean debug);

void setup() {
  pinMode(ledPin, OUTPUT);
  pinMode(sensorPin, INPUT);

  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print("Circuitdigest");
  lcd.setCursor(0, 1);
  lcd.print("Sensor Warming");
  delay(2000);
  lcd.clear();

  Serial.begin(9600);
  esp8266.begin(9600);

  sendData("AT+RST\r\n", 2000, DEBUG);
  sendData("AT+CWMODE=2\r\n", 1000, DEBUG);
  sendData("AT+CIFSR\r\n", 1000, DEBUG);
  sendData("AT+CIPMUX=1\r\n", 1000, DEBUG);
  sendData("AT+CIPSERVER=1,80\r\n", 1000, DEBUG);

  Serial.println("Setup complete. Monitoring air quality...");
  lcd.setCursor(0, 0);
  lcd.print("Air Quality Init");
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - lastReadTime >= sampleInterval) {
    lastReadTime = currentMillis;

    int sensorValue = analogRead(sensorPin);

    String status;

    if (sensorValue <= thresholdValue) {
      status = "Fresh";
      digitalWrite(ledPin, LOW);
    } else {
      status = "Polluted";
      digitalWrite(ledPin, HIGH);
    }

    Serial.print("Air Quality (Analog): ");
    Serial.println(sensorValue);

    Serial.print("Status: ");
    Serial.println(status);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Air Val:");
    lcd.print(sensorValue);

    lcd.setCursor(0, 1);
    lcd.print("Status:");
    lcd.print(status);

    if (esp8266.available()) {
      char ipd[] = "+IPD,";

      if (esp8266.find(ipd)) {
        delay(500);

        int connectionId = esp8266.read() - '0';

        String webpage = "<h1>IoT Air Pollution Monitoring System</h1>";
        webpage += "<p><h2>";
        webpage += "Air Value: ";
        webpage += sensorValue;
        webpage += "<br>";
        webpage += status;
        webpage += "</h2></p>";

        String cipSend = "AT+CIPSEND=" + String(connectionId) + "," + String(webpage.length()) + "\r\n";

        sendData(cipSend, 1000, DEBUG);
        sendData(webpage, 1000, DEBUG);

        String closeCommand = "AT+CIPCLOSE=" + String(connectionId) + "\r\n";
        sendData(closeCommand, 3000, DEBUG);
      }
    }
  }
}

String sendData(String command, const int timeout, boolean debug) {
  String response = "";

  esp8266.print(command);

  long int time = millis();

  while ((time + timeout) > millis()) {
    while (esp8266.available()) {
      char c = esp8266.read();
      response += c;
    }
  }

  if (debug) {
    Serial.print(response);
  }

  return response;
}
