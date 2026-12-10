# Smart Footwear --- Complete Project Context

**Status:** Development handoff, 10 December 2026\
**Project type:** PDD / ECE wearable IoT prototype\
**Purpose:** Provide the complete context for continuing development of a mobile software application integrated with the existing ESP32 firmware.

## 1. Project title

Design and Development of IoT-Based Smart Footwear for Real-Time Foot Pressure Monitoring and Step Tracking Using ESP32.

## 2. Objective and scope

Build a portable smart shoe that monitors relative pressure at the heel, mid-foot and toe, detects motion and estimates steps using an MPU6050, and presents live readings on a mobile device over Wi-Fi. The ESP32 hosts the current responsive web application itself. After initial programming, no laptop, router or internet connection is needed. A separate native mobile application is a proposed next stage, not an existing deliverable.

## 3. Hardware inventory and proposed configuration

  -------------------------------------------------------------------------------------------------------------------
  Component                                                          Quantity Purpose
  ---------------------------------------------- ---------------------------- ---------------------------------------
  ESP32 DevKit V1                                                           1 Processing, ADC, Wi-Fi and web server

  Two-terminal FSR                                                          3 Heel, mid-foot, toe sensing

  10 kΩ resistor                                                            3 Individual FSR voltage dividers

  MPU6050 (GY-521)                                                          1 Acceleration and gyroscope

  Momentary push button                                                     1 Toggle monitoring

  Physical ON/OFF switch                                                    1 Disconnect battery power

  18650 Li-ion cells                                               2 proposed Portable power

  Series holder and suitable 2S BMS/protection                         1 each Protected battery pack

  LM2596 buck converter                                                     1 Regulated 5 V supply

  Breadboard and jumper wires                                     As required Prototype wiring

  Shoe, insole, plastic enclosure, Velcro                         As required Wearable mounting
  -------------------------------------------------------------------------------------------------------------------

The two-cell battery arrangement is an assumption from the design discussion; actual cell count, protection and converter output have not been verified.

## 4. Exact wiring

### Breadboard and pressure sensors

Connect ESP32 3.3V to the positive breadboard rail and GND to the negative rail. Example rows below assume a standard breadboard with A--E connected within each numbered row. Bridge split power rails if necessary.

  Sensor     Terminal 1   Terminal 2   ESP32 jumper   Resistor
  ---------- ------------ ------------ -------------- -----------------------
  Heel       3.3V rail    A10          B10 → GPIO34   C10 → GND rail, 10 kΩ
  Mid-foot   3.3V rail    A15          B15 → GPIO35   C15 → GND rail, 10 kΩ
  Toe        3.3V rail    A20          B20 → GPIO32   C20 → GND rail, 10 kΩ

Each FSR forms its own divider: `3.3V → FSR → ADC node → 10 kΩ → GND`. FSRs are nonpolarized. Removing the resistors normally does not damage input-configured ESP32 pins at 3.3V, but produces unreliable readings; retain all three. Never short the rails or feed 5V into the ADC pins.

### MPU6050

  MPU6050         ESP32 / breadboard
  --------------- ------------------------
  VCC             3.3V rail
  GND             GND rail
  SDA             GPIO21
  SCL             GPIO22
  AD0             GND (I2C address 0x68)
  INT, XDA, XCL   Unconnected

### Push button

Connect one terminal to GPIO25 and the other to GND. The firmware uses INPUT_PULLUP; no external resistor is required. For a four-pin button use contacts that close only when pressed. This button toggles monitoring, not physical power.

### Battery, switch and converter

  From                         To
  ---------------------------- ----------------------------
  Protected 2S pack positive   Physical switch terminal 1
  Switch terminal 2            LM2596 IN+
  Protected pack negative      LM2596 IN−
  LM2596 OUT+                  ESP32 VIN/5V input
  LM2596 OUT−                  ESP32 GND

Two series cells provide 7.4V nominal and 8.4V fully charged. Use a suitable protected pack and 2S charger. Verify converter output at 5V with a multimeter before connecting the ESP32. A typical LM2596 may lose regulation as battery voltage falls; verify operation under load. A single 3.7V cell cannot be stepped up to 5V by this buck converter; use a suitable boost converter or USB power bank instead. Do not connect raw lithium cells to the 3.3V pin. Disconnect USB before using external VIN power unless the board explicitly supports simultaneous supplies. Keep 5V separate from the sensor rail.

## 5. Physical housing

Place the three FSRs under a thin removable insole at heel, mid-foot and toe. Route flexible wires along the shoe edge with strain relief. Secure the MPU6050 rigidly to the shoe. Mount the ESP32, resistors and breadboard in an external plastic enclosure attached by Velcro; size the enclosure to the actual breadboard and components. Keep the protected battery secured externally, away from foot pressure, moisture and exposed conductors. Test on a bench before wearing.

## 6. Software architecture

-   Arduino IDE with ESP32 board package; select ESP32 Dev Module for the assumed board.
-   Embedded C++ firmware, built-in WiFi, WebServer and Wire libraries.
-   Install Adafruit MPU6050, Adafruit Unified Sensor and Adafruit BusIO.
-   Embedded HTML/CSS/JavaScript dashboard served from ESP32 flash memory.
-   ESP32 access point, HTTP server on port 80, JSON sensor responses.
-   Serial Monitor at 115200 baud for debugging; credentials intentionally not printed.
-   Wi-Fi SSID: `SMART_FOOTWEAR`; password: `12345678` (prototype only; change for deployment).
-   Default local dashboard: `http://192.168.4.1/`.

## 7. Sensor processing and dashboard behavior

The firmware uses 12-bit ADC readings, maps 0--3500 to 0--100% and clamps the result. These are relative pressure indicators, not calibrated force or medical measurements. The dominant region is determined from the three sensor readings. MPU6050 acceleration and gyroscope readings are used for pitch, roll, motion and activity classification. Sampling is scheduled every 20 ms while monitoring is enabled.

Step detection uses acceleration magnitude `sqrt(ax² + ay² + az²)` and motion `abs(acceleration - 9.81)`. Rearm below 0.7 m/s², count above 1.8 m/s² when at least 350 ms has elapsed since the last step, then disarm until rearmed. Activity labels include STATIONARY, MOVING and WALKING. The count estimates motion events from one shoe; it is not validated as a whole-body pedometer. Adjust thresholds after walking tests if needed. Steps are held in RAM and reset after reboot. The dashboard supports monitoring toggle and step reset.

## 8. HTTP API contract for the next application

Base URL: `http://192.168.4.1`.

  Method   Route       Response / action
  -------- ----------- -----------------------------------
  GET      `/`         Existing HTML dashboard
  GET      `/data`     JSON snapshot
  POST     `/toggle`   Toggle monitoring; plain text OK
  POST     `/reset`    Reset step counter; plain text OK

JSON fields (exact names from firmware):

  ---------------------------------------------------------------------------------------------
  Fields                              Meaning
  ----------------------------------- ---------------------------------------------------------
  status                              ON / OFF

  heel, mid, toe                      Relative pressure percentages

  heelRaw, midRaw, toeRaw             Raw ADC values

  steps                               Estimated step count

  activity                            Activity classification

  pressure                            Dominant pressure region or status

  pitch, roll                         Degrees

  ax, ay, az                          Acceleration in m/s²

  gx, gy, gz                          Angular velocity in rad/s

  acceleration, motion                Acceleration magnitude and deviation from gravity, m/s²

  mpu                                 CONNECTED / NOT DETECTED
  ---------------------------------------------------------------------------------------------

## 9. Proposed separate software application

Preserve the existing hardware pins and API contract. Build a mobile-first dashboard showing connection status, total steps, activity, three pressure bars or foot heat map, raw values, pitch/roll, accelerometer and gyroscope, motion intensity, and MPU status. Include start/stop and reset controls, error states, reconnect behavior and last-update time. Poll the data endpoint around twice per second as a starting point. Never display simulated data as live data.

For the simplest deployment, retain the ESP32-hosted web dashboard (same-origin requests). A separate native Android/iOS app or WebView is a future option. It must handle local network permissions and HTTP restrictions appropriate to the platform. A separately hosted browser frontend may encounter CORS, mixed-content and local-network restrictions; the existing firmware does not implement a cross-origin API policy. No cloud backend, database, APK, remote internet access or historical persistence has been implemented. Do not assume these exist. If adding them, design explicitly and protect access to the device.

## 10. Operation and troubleshooting

1.  Assemble and check wiring with power disconnected.
2.  Upload the firmware over USB and check Serial Monitor for MPU6050, Wi-Fi and server status.
3.  Connect the phone to SMART_FOOTWEAR and choose to remain connected even if it reports no internet.
4.  Open the local HTTP URL in the browser; do not substitute HTTPS.
5.  Press each FSR independently and confirm the correct region responds. Move the shoe and check step counts.
6.  Disconnect USB and connect verified regulated battery power. Turn on the physical switch and repeat tests.
7.  If the dashboard does not open, verify AP visibility, connection and power stability; isolate with a simple ESP32 AP test if needed.

## 11. Development history and current status

-   Initial design used three FSRs, MPU6050, ESP32 and a push button with mobile web monitoring.
-   Step counting was revised to use movement from the MPU6050 rather than FSR pressure alone.
-   Local website access problems were discussed; an isolated AP test sketch was suggested.
-   Latest source was revised to suppress Wi-Fi name, password and IP printing in Serial Monitor while retaining the dashboard and API.
-   Breadboard-free soldered wiring was considered; the latest requested hardware configuration uses a breadboard.
-   Battery-powered operation with switch and buck converter was designed for laptop-independent use.
-   The next goal is a dedicated software application using the existing firmware and sensor data.

**Verification limits:** The final source was inspected, but compilation, physical battery wiring, sensor calibration, step accuracy and live application operation have not been independently verified here. The dashboard design discussed earlier used illustrative values, not actual measurements.

## 12. Complete existing Arduino firmware

The following is the complete latest available `Smart_Footwear_Final.ino`, preserved as supplied in the previous development stage. No new firmware behavior has been introduced in this handoff.

``` cpp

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
```
