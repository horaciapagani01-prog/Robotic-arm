/*
  ESP32 Robotic Arm Controller
  ----------------------------
  Controls 3x SG90 servos (base, shoulder, elbow) + 1 DC gripper motor via L298N.
  Hosts a webpage with sliders/buttons — open the ESP32's IP address in your
  phone's browser to control the arm in real time.

  REQUIRED LIBRARY: ESP32Servo (install via Arduino Library Manager)

  Wiring (change pin numbers below if your board differs):
    Servo 1 (Base)     -> GPIO 13
    Servo 2 (Shoulder)  -> GPIO 12
    Servo 3 (Elbow)     -> GPIO 14
    L298N IN1           -> GPIO 27
    L298N IN2           -> GPIO 26
*/

#include <WiFi.h>
#include <ESP32Servo.h>

-
const char* ssid     = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";


const int BASE_PIN     = 13;
const int SHOULDER_PIN = 12;
const int ELBOW_PIN    = 14;
const int MOTOR_IN1    = 27;
const int MOTOR_IN2    = 26;


Servo baseServo;
Servo shoulderServo;
Servo elbowServo;


int baseAngle     = 90;
int shoulderAngle = 90;
int elbowAngle    = 90;


const int BASE_MIN = 0,     BASE_MAX = 180;
const int SHOULDER_MIN = 20, SHOULDER_MAX = 160;  // avoid crashing into base
const int ELBOW_MIN = 10,    ELBOW_MAX = 170;      // avoid crashing into upper arm

WiFiServer server(80);

void setup() {
  Serial.begin(115200);

  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, LOW);

  
  baseServo.attach(BASE_PIN);
  shoulderServo.attach(SHOULDER_PIN);
  elbowServo.attach(ELBOW_PIN);


  baseServo.write(baseAngle);
  delay(200);
  shoulderServo.write(shoulderAngle);
  delay(200);
  elbowServo.write(elbowAngle);
  delay(200);


  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Connected! Open this in your browser: http://");
  Serial.println(WiFi.localIP());

  server.begin();
}

void loop() {
  WiFiClient client = server.available();
  if (!client) return;

  String request = "";
  while (client.connected() && client.available()) {
    char c = client.read();
    request += c;
    if (c == '\n' && request.endsWith("\r\n\r\n")) break;
  }

  // ---------- Handle control commands ----------
  if (request.indexOf("GET /set?base=") >= 0) {
    int idx = request.indexOf("base=") + 5;
    int val = request.substring(idx, request.indexOf('&', idx) > 0 ? request.indexOf('&', idx) : request.indexOf(' ', idx)).toInt();
    baseAngle = constrain(val, BASE_MIN, BASE_MAX);
    baseServo.write(baseAngle);
  }
  if (request.indexOf("shoulder=") >= 0) {
    int idx = request.indexOf("shoulder=") + 9;
    int val = request.substring(idx, request.indexOf('&', idx) > 0 ? request.indexOf('&', idx) : request.indexOf(' ', idx)).toInt();
    shoulderAngle = constrain(val, SHOULDER_MIN, SHOULDER_MAX);
    delay(15); // small stagger to reduce simultaneous current spike
    shoulderServo.write(shoulderAngle);
  }
  if (request.indexOf("elbow=") >= 0) {
    int idx = request.indexOf("elbow=") + 6;
    int val = request.substring(idx, request.indexOf('&', idx) > 0 ? request.indexOf('&', idx) : request.indexOf(' ', idx)).toInt();
    elbowAngle = constrain(val, ELBOW_MIN, ELBOW_MAX);
    delay(15);
    elbowServo.write(elbowAngle);
  }
  if (request.indexOf("GET /gripper=open") >= 0) {
    digitalWrite(MOTOR_IN1, HIGH);
    digitalWrite(MOTOR_IN2, LOW);
    delay(500); // run gripper motor briefly, adjust timing to your mechanism
    digitalWrite(MOTOR_IN1, LOW);
    digitalWrite(MOTOR_IN2, LOW);
  }
  if (request.indexOf("GET /gripper=close") >= 0) {
    digitalWrite(MOTOR_IN1, LOW);
    digitalWrite(MOTOR_IN2, HIGH);
    delay(500);
    digitalWrite(MOTOR_IN1, LOW);
    digitalWrite(MOTOR_IN2, LOW);
  }

  
  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<style>body{font-family:sans-serif;text-align:center;background:#222;color:#eee;}";
  html += "input[type=range]{width:80%;} button{padding:15px 25px;margin:10px;font-size:18px;border-radius:8px;border:none;}";
  html += ".open{background:#4caf50;color:white;} .close{background:#f44336;color:white;}</style></head><body>";
  html += "<h2>Robotic Arm Control</h2>";

  html += "<p>Base: <span id='bv'>" + String(baseAngle) + "</span></p>";
  html += "<input type='range' min='" + String(BASE_MIN) + "' max='" + String(BASE_MAX) + "' value='" + String(baseAngle) + "' onchange=\"fetch('/set?base='+this.value);document.getElementById('bv').innerText=this.value\">";

  html += "<p>Shoulder: <span id='sv'>" + String(shoulderAngle) + "</span></p>";
  html += "<input type='range' min='" + String(SHOULDER_MIN) + "' max='" + String(SHOULDER_MAX) + "' value='" + String(shoulderAngle) + "' onchange=\"fetch('/set?shoulder='+this.value);document.getElementById('sv').innerText=this.value\">";

  html += "<p>Elbow: <span id='ev'>" + String(elbowAngle) + "</span></p>";
  html += "<input type='range' min='" + String(ELBOW_MIN) + "' max='" + String(ELBOW_MAX) + "' value='" + String(elbowAngle) + "' onchange=\"fetch('/set?elbow='+this.value);document.getElementById('ev').innerText=this.value\">";

  html += "<br><button class='open' onclick=\"fetch('/gripper=open')\">Open Gripper</button>";
  html += "<button class='close' onclick=\"fetch('/gripper=close')\">Close Gripper</button>";
  html += "</body></html>";

  client.println("HTTP/1.1 200 OK");
  client.println("Content-type:text/html");
  client.println("Connection: close");
  client.println();
  client.println(html);
  client.stop();
}
