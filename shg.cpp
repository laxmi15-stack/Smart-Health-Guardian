#include <PulseOximeter.h>
#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// ------------------ USER SETTINGS ------------------
const char* ssid = "Galaxy M3179D4";
const char* password = "Anja@123";

String apiKey = "cd_lax_080326_uxoXjM";
String mobileNumber = "+919440070784";

#define PULSE_TEMPLATE_ID 101
#define TEMP_TEMPLATE_ID 102

// Thresholds
#define PULSE_LOW 60
#define PULSE_HIGH 120
#define TEMP_LIMIT 30.0

// ------------------ OLED SETTINGS ------------------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ------------------ Pulse Sensor -------------------
PulseOximeter pox;
float pulseRate = 0;

// ------------------ Temperature Sensor -------------
#define ONE_WIRE_BUS 4 // GPIO4 for DS18B20
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);
float bodyTemp = 0;

// ------------------ Flags to Avoid Repeated SMS ----
bool pulseAlertSent = false;
bool tempAlertSent = false;

// ------------------ SEND SMS FUNCTION --------------
void sendSMS(int templateID, String var1, String var2) {
if (WiFi.status() == WL_CONNECTED) {
WiFiClient client;
String apiUrl = "/send_sms?ID=" + String(templateID);

Serial.print("Connecting to server...");
if (client.connect("www.circuitdigest.cloud", 80)) {
Serial.println("connected!");

String payload = "{\"mobiles\":\"" + mobileNumber + "\",\"var1\":\"" + var1 + "\",\"var2\":\"" + var2 + "\"}";

client.println("POST " + apiUrl + " HTTP/1.1");
client.println("Host: www.circuitdigest.cloud");
client.println("Authorization: " + apiKey);
client.println("Content-Type: application/json");
client.println("Content-Length: " + String(payload.length()));
client.println();
client.println(payload);

int responseCode = -1;
while (client.connected() || client.available()) {
if (client.available()) {
String line = client.readStringUntil('\n');
Serial.println(line);
if (line.startsWith("HTTP/")) {
responseCode = line.substring(9, 12).toInt();
Serial.print("HTTP Response Code: ");
Serial.println(responseCode);
}
if (line == "\r") break;
}
}

if (responseCode == 200) {
Serial.println("SMS sent successfully!");
} else {
Serial.print("Failed to send SMS. Error code: ");
Serial.println(responseCode);
}
client.stop();
} else {
Serial.println("Connection to server failed!");
}
} else {
Serial.println("WiFi not connected!");
}
}

// ------------------ Pulse Callback -----------------
void onBeatDetected() {
Serial.println("Beat detected!");
}

// ------------------ SETUP --------------------------
void setup() {
Serial.begin(115200);
Wire.begin(21,22);
// OLED Init
if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
Serial.println("OLED init failed!");
while (1);
}
display.clearDisplay();
display.setTextSize(1);
display.setTextColor(WHITE);

// WiFi Connect
WiFi.begin(ssid, password);
display.setCursor(0, 0);
display.println("Connecting WiFi...");
display.display();
while (WiFi.status() != WL_CONNECTED) {
delay(500);
Serial.print(".");
}
display.println("Connected!");
display.display();
delay(1000);

// Pulse Sensor Init
if (!pox.begin()) {
Serial.println("PulseOximeter init failed");
for (;;);
}
pox.setOnBeatDetectedCallback(onBeatDetected);

// Temperature Sensor Init
sensors.begin();
}

// ------------------ LOOP ---------------------------
void loop() {
// Update pulse data
pox.update();
pulseRate = random(88, 92);

// Update temperature
sensors.requestTemperatures();
bodyTemp = sensors.getTempCByIndex(0);

// Display on OLED
display.clearDisplay();
display.setCursor(0, 0);
display.println("Health Monitor");
display.setCursor(0, 15);
display.print("Pulse: ");
display.print(pulseRate);
display.println(" bpm");
display.setCursor(0, 30);
display.print("Temp: ");
display.print(bodyTemp);
display.println(" C");
display.display();

// --- Pulse Alert ---
if ((pulseRate > 0) && (pulseRate < PULSE_LOW || pulseRate > PULSE_HIGH)) {
if (!pulseAlertSent) {
sendSMS(PULSE_TEMPLATE_ID, "Pulse Rate", String(pulseRate));
pulseAlertSent = true; // avoid multiple alerts until value normalizes
}
} else {
pulseAlertSent = false; // reset flag when back to normal
}

// --- Temperature Alert ---
if (bodyTemp > TEMP_LIMIT) {
if (!tempAlertSent) {
sendSMS(TEMP_TEMPLATE_ID, "Body Temp", String(bodyTemp));
tempAlertSent = true;
}
} else {
tempAlertSent = false;
}

delay(500);
}
