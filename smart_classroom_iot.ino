#include <WiFi.h>
#include <Firebase_ESP_Client.h>

#define WIFI_SSID "iQOO Z11x 5G"
#define WIFI_PASSWORD "Shiva@56"

#define API_KEY "AIzaSyBRLDv5wDWZM9ol9BK33_66zxj8NZyA1CU"
#define DATABASE_URL "https://smartclassroomiot-fbbe7-default-rtdb.firebaseio.com/"

#define IR1 23
#define IR2 22

#define RELAY1 18
#define LED2 4

#define VOLTAGE_PIN 34

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// Modes
String zone1Mode = "AUTO";
String zone2Mode = "AUTO";

// Manual Controls
int zone1LightControl = 0;
int zone1FanControl = 0;
int zone2LightControl = 0;

unsigned long lastFirebaseUpdate = 0;
const unsigned long firebaseInterval = 2000;

void setup() {

  Serial.begin(115200);

  pinMode(IR1, INPUT);
  pinMode(IR2, INPUT);

  pinMode(RELAY1, OUTPUT);
  pinMode(LED2, OUTPUT);

  // OFF initially
  digitalWrite(RELAY1, HIGH);
  digitalWrite(LED2, LOW);

  // WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting WiFi");

  int count = 0;

  while (WiFi.status() != WL_CONNECTED && count < 30) {
    Serial.print(".");
    delay(500);
    count++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected");
    Serial.println(WiFi.localIP());
  }
  else {
    Serial.println("\nWiFi Connection Failed");
    return;
  }

  // Firebase
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("Firebase SignUp Success");
  }
  else {
    Serial.println(config.signer.signupError.message.c_str());
  }

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.println("Firebase Ready");
}

void loop() {

  // =====================================
  // READ SENSORS
  // =====================================

  int sensor1 = digitalRead(IR1);
  int sensor2 = digitalRead(IR2);

  bool zone1Occupied = (sensor1 == LOW);
  bool zone2Occupied = (sensor2 == LOW);

  String zone1Occupancy =
      zone1Occupied ? "OCCUPIED" : "EMPTY";

  String zone2Occupancy =
      zone2Occupied ? "OCCUPIED" : "EMPTY";

  // =====================================
  // READ FIREBASE SETTINGS
  // =====================================

  if (Firebase.ready()) {

    if (Firebase.RTDB.getString(&fbdo, "/zone1/mode"))
      zone1Mode = fbdo.stringData();

    if (Firebase.RTDB.getString(&fbdo, "/zone2/mode"))
      zone2Mode = fbdo.stringData();

    if (Firebase.RTDB.getInt(&fbdo, "/zone1/lightControl"))
      zone1LightControl = fbdo.intData();

    if (Firebase.RTDB.getInt(&fbdo, "/zone1/fanControl"))
      zone1FanControl = fbdo.intData();

    if (Firebase.RTDB.getInt(&fbdo, "/zone2/lightControl"))
      zone2LightControl = fbdo.intData();
  }

  // =====================================
  // DEVICE CONTROL LOGIC
  // =====================================

  // Zone 1 Relay
  if (zone1Mode == "AUTO") {

    digitalWrite(
      RELAY1,
      zone1Occupied ? LOW : HIGH
    );

  } else {

    if (zone1LightControl == 1 ||
        zone1FanControl == 1)
      digitalWrite(RELAY1, LOW);
    else
      digitalWrite(RELAY1, HIGH);
  }

  // Zone 2 LED

  if (zone2Mode == "AUTO") {

    digitalWrite(
      LED2,
      zone2Occupied ? HIGH : LOW
    );

  } else {

    digitalWrite(
      LED2,
      zone2LightControl ? HIGH : LOW
    );
  }

  // =====================================
  // STATUS STRINGS FOR DASHBOARD
  // =====================================

  String zone1Light;
  String zone1Fan;

  if (zone1Mode == "AUTO") {

    zone1Light =
        zone1Occupied ? "ON" : "OFF";

    zone1Fan =
        zone1Occupied ? "ON" : "OFF";

  } else {

    zone1Light =
        (zone1LightControl == 1)
        ? "ON"
        : "OFF";

    zone1Fan =
        (zone1FanControl == 1)
        ? "ON"
        : "OFF";
  }

  String zone2Light;

  if (zone2Mode == "AUTO") {

    zone2Light =
        zone2Occupied ? "ON" : "OFF";

  } else {

    zone2Light =
        zone2LightControl
        ? "ON"
        : "OFF";
  }

  // =====================================
  // VOLTAGE SENSOR
  // =====================================

  int adcValue = analogRead(VOLTAGE_PIN);

  float sensorVoltage =
      adcValue * (3.3 / 4095.0);

  float actualVoltage =
      sensorVoltage * 5.0;

  // =====================================
  // UPDATE FIREBASE
  // =====================================

  if (Firebase.ready() &&
      millis() - lastFirebaseUpdate >= firebaseInterval) {

    lastFirebaseUpdate = millis();

    // Zone 1
    Firebase.RTDB.setString(
      &fbdo,
      "/zone1/occupancy",
      zone1Occupancy
    );

    Firebase.RTDB.setString(
      &fbdo,
      "/zone1/light",
      zone1Light
    );

    Firebase.RTDB.setString(
      &fbdo,
      "/zone1/fan",
      zone1Fan
    );

    // Zone 2
    Firebase.RTDB.setString(
      &fbdo,
      "/zone2/occupancy",
      zone2Occupancy
    );

    Firebase.RTDB.setString(
      &fbdo,
      "/zone2/light",
      zone2Light
    );

    // Voltage
    Firebase.RTDB.setFloat(
      &fbdo,
      "/voltage",
      actualVoltage
    );

    // Heartbeat
    Firebase.RTDB.setInt(
      &fbdo,
      "/lastUpdate",
      millis()
    );

    Serial.println("Firebase Updated");
  }

  delay(1);
}
