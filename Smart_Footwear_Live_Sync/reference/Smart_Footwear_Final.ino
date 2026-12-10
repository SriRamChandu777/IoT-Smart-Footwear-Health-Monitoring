
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <math.h>

// ========================================
// PIN CONFIGURATION
// ========================================

#define FSR_HEEL 34
#define FSR_MID 35
#define FSR_TOE 32
#define BUTTON 25

#define SDA_PIN 21
#define SCL_PIN 22

// ========================================
// WIFI CONFIGURATION
// ========================================

const char* ssid = "SMART_FOOTWEAR";
const char* password = "12345678";

WebServer server(80);
Adafruit_MPU6050 mpu;

// ========================================
// SYSTEM VARIABLES
// ========================================

bool systemON = true;
bool mpuOK = false;
bool motionArmed = false;

int heel = 0;
int mid = 0;
int toe = 0;

int heelRaw = 0;
int midRaw = 0;
int toeRaw = 0;

float ax = 0;
float ay = 0;
float az = 0;

float gx = 0;
float gy = 0;
float gz = 0;

float pitch = 0;
float roll = 0;

float acceleration = 0;
float rotation = 0;
float motion = 0;

unsigned long steps = 0;
unsigned long lastStep = 0;
unsigned long lastSample = 0;

String activity = "STATIONARY";
String pressure = "NO PRESSURE";

// ========================================
// SENSOR SENSITIVITY
// ========================================

const int FSR_MAX = 3500;

// MPU6050 step detection thresholds
const float STEP_HIGH = 1.8;
const float STEP_LOW = 0.7;

const unsigned long STEP_INTERVAL = 350;

// ========================================
// MOBILE WEB DASHBOARD
// ========================================

const char webpage[] PROGMEM = R"rawliteral(

<!DOCTYPE html>
<html>

<head>

<meta name="viewport"
content="width=device-width, initial-scale=1">

<title>Smart Footwear</title>

<style>

body {
  background: #0f172a;
  color: white;
  font-family: Arial, sans-serif;
  text-align: center;
  margin: 0;
  padding: 15px;
}

h1 {
  color: #38bdf8;
  font-size: 28px;
}

.container {
  max-width: 650px;
  margin: auto;
}

.card {
  background: #1e293b;
  padding: 18px;
  margin: 12px 0;
  border-radius: 15px;
}

.value {
  font-size: 30px;
  font-weight: bold;
  color: #38bdf8;
  margin-top: 10px;
}

.stepvalue {
  font-size: 55px;
  font-weight: bold;
  color: #22c55e;
}

.bar {
  background: #334155;
  height: 18px;
  border-radius: 10px;
  overflow: hidden;
  margin-top: 10px;
}

.fill {
  background: #22c55e;
  height: 100%;
  width: 0%;
  transition: width 0.2s;
}

button {
  background: #0284c7;
  color: white;
  border: none;
  padding: 15px 22px;
  margin: 5px;
  border-radius: 10px;
  font-size: 16px;
  cursor: pointer;
}

small {
  color: #94a3b8;
}

</style>

</head>

<body>

<div class="container">

<h1>SMART FOOTWEAR</h1>

<p>PDD - IoT Based Foot Monitoring System</p>

<div class="card">

SYSTEM STATUS

<div class="value" id="status">--</div>

</div>

<div class="card">

ESTIMATED STEP COUNT

<div class="stepvalue" id="steps">0</div>

<p>MPU6050 Motion Based Detection</p>

</div>

<div class="card">

ACTIVITY STATUS

<div class="value" id="activity">--</div>

</div>

<div class="card">

HEEL PRESSURE - FSR 1

<div class="value" id="heel">0%</div>

<div class="bar">
<div class="fill" id="heelBar"></div>
</div>

<p id="heelRaw"></p>

</div>

<div class="card">

MID-FOOT PRESSURE - FSR 2

<div class="value" id="mid">0%</div>

<div class="bar">
<div class="fill" id="midBar"></div>
</div>

<p id="midRaw"></p>

</div>

<div class="card">

TOE PRESSURE - FSR 3

<div class="value" id="toe">0%</div>

<div class="bar">
<div class="fill" id="toeBar"></div>
</div>

<p id="toeRaw"></p>

</div>

<div class="card">

PRESSURE DISTRIBUTION

<div class="value" id="pressure">--</div>

</div>

<div class="card">

MPU6050 STATUS

<div class="value" id="mpu">--</div>

</div>

<div class="card">

FOOT ORIENTATION

<p>Pitch: <span id="pitch">0</span> deg</p>

<p>Roll: <span id="roll">0</span> deg</p>

</div>

<div class="card">

ACCELEROMETER (m/s2)

<p>X: <span id="ax">0</span></p>

<p>Y: <span id="ay">0</span></p>

<p>Z: <span id="az">0</span></p>

<p>Total Acceleration:
<span id="acceleration">0</span></p>

</div>

<div class="card">

GYROSCOPE (rad/s)

<p>X: <span id="gx">0</span></p>

<p>Y: <span id="gy">0</span></p>

<p>Z: <span id="gz">0</span></p>

</div>

<div class="card">

MOTION INTENSITY (m/s2)

<div class="value" id="motion">0</div>

</div>

<button onclick="toggleSystem()">

SYSTEM ON / OFF

</button>

<button onclick="resetSteps()">

RESET STEPS

</button>

<p id="connection">Connecting...</p>

<small>
Prototype readings only.
Pressure and step count are estimates.
</small>

</div>

<script>

function show(id, value) {

  document.getElementById(id).innerText = value;

}

function updatePressure(id, value) {

  show(id, value + "%");

  let bar = document.getElementById(id + "Bar");

  bar.style.width = value + "%";

  if(value >= 75) {

    bar.style.background = "#ef4444";

  } else if(value >= 40) {

    bar.style.background = "#f59e0b";

  } else {

    bar.style.background = "#22c55e";

  }

}

async function updateData() {

  try {

    let response = await fetch("/data", {
      cache: "no-store"
    });

    let d = await response.json();

    show("status", d.status);

    document.getElementById("status").style.color =
      d.status === "ON" ? "#22c55e" : "#ef4444";

    show("steps", d.steps);
    show("activity", d.activity);

    updatePressure("heel", d.heel);
    updatePressure("mid", d.mid);
    updatePressure("toe", d.toe);

    show("heelRaw", "ADC: " + d.heelRaw);
    show("midRaw", "ADC: " + d.midRaw);
    show("toeRaw", "ADC: " + d.toeRaw);

    show("pressure", d.pressure);
    show("mpu", d.mpu);

    show("pitch", d.pitch);
    show("roll", d.roll);

    show("ax", d.ax);
    show("ay", d.ay);
    show("az", d.az);

    show("gx", d.gx);
    show("gy", d.gy);
    show("gz", d.gz);

    show("acceleration", d.acceleration);
    show("motion", d.motion);

    show("connection",
         "WIFI CONNECTED - LIVE MONITORING");

    document.getElementById("connection").style.color =
      "#22c55e";

  } catch(error) {

    show("connection", "CONNECTION LOST");

    document.getElementById("connection").style.color =
      "#ef4444";

  }

  setTimeout(updateData, 500);

}

async function toggleSystem() {

  await fetch("/toggle", {
    method: "POST"
  });

}

async function resetSteps() {

  await fetch("/reset", {
    method: "POST"
  });

}

updateData();

</script>

</body>

</html>

)rawliteral";

// ========================================
// READ FSR SENSOR
// ========================================

int readFSR(int pin) {

  long total = 0;

  for(int i = 0; i < 10; i++) {

    total += analogRead(pin);

  }

  return total / 10;

}

// ========================================
// CONVERT FSR TO PERCENTAGE
// ========================================

int percentage(int value) {

  return constrain(
    map(value, 0, FSR_MAX, 0, 100),
    0,
    100
  );

}

// ========================================
// SYSTEM ON/OFF
// ========================================

void toggleMonitoring() {

  systemON = !systemON;

  motionArmed = false;

  lastStep = millis();

  if(!systemON) {

    heel = 0;
    mid = 0;
    toe = 0;

    heelRaw = 0;
    midRaw = 0;
    toeRaw = 0;

    ax = 0;
    ay = 0;
    az = 0;

    gx = 0;
    gy = 0;
    gz = 0;

    pitch = 0;
    roll = 0;

    acceleration = 0;
    rotation = 0;
    motion = 0;

    activity = "SYSTEM OFF";
    pressure = "SYSTEM OFF";

    Serial.println("SYSTEM OFF");

  } else {

    activity = "STATIONARY";

    Serial.println("SYSTEM ON");

  }

}

// ========================================
// PUSH BUTTON CONTROL
// ========================================

void checkButton() {

  static int lastReading = HIGH;
  static int stableState = HIGH;

  static unsigned long lastChange = 0;

  int reading = digitalRead(BUTTON);

  if(reading != lastReading) {

    lastChange = millis();

  }

  if(millis() - lastChange > 40) {

    if(reading != stableState) {

      stableState = reading;

      if(stableState == LOW) {

        toggleMonitoring();

      }

    }

  }

  lastReading = reading;

}

// ========================================
// READ THREE FSR SENSORS
// ========================================

void readPressureSensors() {

  heelRaw = readFSR(FSR_HEEL);
  midRaw = readFSR(FSR_MID);
  toeRaw = readFSR(FSR_TOE);

  heel = percentage(heelRaw);
  mid = percentage(midRaw);
  toe = percentage(toeRaw);

  int maxPressure = max(
    heelRaw,
    max(midRaw, toeRaw)
  );

  if(maxPressure < 150) {

    pressure = "NO PRESSURE";

  } else if(heelRaw >= midRaw &&
            heelRaw >= toeRaw) {

    pressure = "HEEL DOMINANT";

  } else if(midRaw >= heelRaw &&
            midRaw >= toeRaw) {

    pressure = "MID-FOOT DOMINANT";

  } else {

    pressure = "TOE DOMINANT";

  }

}

// ========================================
// MPU6050 MOVEMENT AND STEP COUNTING
// ========================================

void readMotionSensor() {

  if(!mpuOK) {

    activity = "MPU NOT DETECTED";

    return;

  }

  sensors_event_t a, g, temp;

  mpu.getEvent(&a, &g, &temp);

  // Accelerometer readings

  ax = a.acceleration.x;
  ay = a.acceleration.y;
  az = a.acceleration.z;

  // Gyroscope readings

  gx = g.gyro.x;
  gy = g.gyro.y;
  gz = g.gyro.z;

  // Foot orientation

  pitch = atan2(
    -ax,
    sqrt(ay * ay + az * az)
  ) * 180.0 / PI;

  roll = atan2(
    ay,
    az
  ) * 180.0 / PI;

  // Total acceleration

  acceleration = sqrt(
    ax * ax +
    ay * ay +
    az * az
  );

  // Total gyroscope rotation

  rotation = sqrt(
    gx * gx +
    gy * gy +
    gz * gz
  );

  // Remove gravitational acceleration

  motion = fabs(acceleration - 9.81f);

  unsigned long now = millis();

  // =====================================
  // MOVEMENT BASED STEP DETECTION
  // =====================================

  // Rearm when acceleration returns
  // close to the stationary level

  if(motion < STEP_LOW) {

    motionArmed = true;

  }

  // Count a new acceleration peak

  if(motionArmed &&
     motion > STEP_HIGH &&
     now - lastStep >= STEP_INTERVAL) {

    steps++;

    lastStep = now;

    motionArmed = false;

    Serial.print("STEP DETECTED: ");

    Serial.println(steps);

  }

  // =====================================
  // ACTIVITY DETECTION
  // =====================================

  if(motion > STEP_LOW ||
     rotation > 0.5) {

    if(steps > 0 &&
       now - lastStep < 1500) {

      activity = "WALKING";

    } else {

      activity = "MOVING";

    }

  } else if(steps > 0 &&
            now - lastStep < 700) {

    activity = "WALKING";

  } else {

    activity = "STATIONARY";

  }

}

// ========================================
// SEND SENSOR DATA TO MOBILE
// ========================================

void sendData() {

  String json = "{";

  json += "\"status\":\"";
  json += systemON ? "ON" : "OFF";
  json += "\",";

  json += "\"heel\":" + String(heel) + ",";
  json += "\"mid\":" + String(mid) + ",";
  json += "\"toe\":" + String(toe) + ",";

  json += "\"heelRaw\":" + String(heelRaw) + ",";
  json += "\"midRaw\":" + String(midRaw) + ",";
  json += "\"toeRaw\":" + String(toeRaw) + ",";

  json += "\"steps\":" + String(steps) + ",";

  json += "\"activity\":\"" + activity + "\",";

  json += "\"pressure\":\"" + pressure + "\",";

  json += "\"pitch\":" + String(pitch, 1) + ",";
  json += "\"roll\":" + String(roll, 1) + ",";

  json += "\"ax\":" + String(ax, 2) + ",";
  json += "\"ay\":" + String(ay, 2) + ",";
  json += "\"az\":" + String(az, 2) + ",";

  json += "\"gx\":" + String(gx, 2) + ",";
  json += "\"gy\":" + String(gy, 2) + ",";
  json += "\"gz\":" + String(gz, 2) + ",";

  json += "\"acceleration\":" +
          String(acceleration, 2) + ",";

  json += "\"motion\":" + String(motion, 2) + ",";

  json += "\"mpu\":\"";

  json += mpuOK ? "CONNECTED" : "NOT DETECTED";

  json += "\"}";

  server.send(
    200,
    "application/json",
    json
  );

}

// ========================================
// SETUP FUNCTION
// ========================================

void setup() {

  Serial.begin(115200);

  pinMode(FSR_HEEL, INPUT);
  pinMode(FSR_MID, INPUT);
  pinMode(FSR_TOE, INPUT);

  pinMode(BUTTON, INPUT_PULLUP);

  analogReadResolution(12);

  analogSetPinAttenuation(
    FSR_HEEL, ADC_11db
  );

  analogSetPinAttenuation(
    FSR_MID, ADC_11db
  );

  analogSetPinAttenuation(
    FSR_TOE, ADC_11db
  );

  // =====================================
  // MPU6050 INITIALIZATION
  // =====================================

  Wire.begin(SDA_PIN, SCL_PIN);

  if(mpu.begin(0x68, &Wire)) {

    mpuOK = true;

    mpu.setAccelerometerRange(
      MPU6050_RANGE_8_G
    );

    mpu.setGyroRange(
      MPU6050_RANGE_500_DEG
    );

    mpu.setFilterBandwidth(
      MPU6050_BAND_21_HZ
    );

    Serial.println("MPU6050 CONNECTED");

  } else {

    mpuOK = false;

    Serial.println("MPU6050 NOT DETECTED");

  }

  // =====================================
  // ESP32 WIFI ACCESS POINT
  // =====================================

  WiFi.mode(WIFI_AP);

  if(WiFi.softAP(ssid, password)) {

    Serial.println("WIFI STARTED");

  } else {

    Serial.println("WIFI FAILED");

  }

  Serial.println();
  Serial.println("========================");
  Serial.println("SMART FOOTWEAR SYSTEM");
  Serial.println("========================");




  // =====================================
  // WEB SERVER ROUTES
  // =====================================

  server.on("/", HTTP_GET, []() {

    server.send_P(
      200,
      "text/html",
      webpage
    );

  });

  server.on(
    "/data",
    HTTP_GET,
    sendData
  );

  server.on("/toggle", HTTP_POST, []() {

    toggleMonitoring();

    server.send(
      200,
      "text/plain",
      "OK"
    );

  });

  server.on("/reset", HTTP_POST, []() {

    steps = 0;

    lastStep = millis();

    motionArmed = false;

    Serial.println("STEP COUNT RESET");

    server.send(
      200,
      "text/plain",
      "OK"
    );

  });

  server.begin();

  Serial.println("WEB SERVER STARTED");

  Serial.println("SYSTEM READY");

}

// ========================================
// MAIN LOOP
// ========================================

void loop() {

  server.handleClient();

  checkButton();

  // Read sensors every 20 milliseconds

  if(systemON &&
     millis() - lastSample >= 20) {

    lastSample = millis();

    readPressureSensors();

    readMotionSensor();

  }

  // =====================================
  // SERIAL MONITOR OUTPUT
  // =====================================

  static unsigned long lastPrint = 0;

  if(millis() - lastPrint >= 1000) {

    lastPrint = millis();

    Serial.print("System: ");

    Serial.print(systemON ? "ON" : "OFF");

    Serial.print(" | Heel: ");
    Serial.print(heel);
    Serial.print("%");

    Serial.print(" | Mid: ");
    Serial.print(mid);
    Serial.print("%");

    Serial.print(" | Toe: ");
    Serial.print(toe);
    Serial.print("%");

    Serial.print(" | Steps: ");
    Serial.print(steps);

    Serial.print(" | Motion: ");
    Serial.print(motion, 2);

    Serial.print(" | Activity: ");
    Serial.println(activity);

  }

}
