#include <ESP8266WiFi.h>

const char* ssid = "ECE449deco";
const char* password = "ece449$$";

int P_out = D6;         // Deter signal pin
int Light_out = D5;     // Light signal pin

WiFiServer server(80);

// ---- Static IP configuration ----
IPAddress local_IP(192, 168, 68, 106);
IPAddress gateway(192, 168, 68, 1);
IPAddress subnet(255, 255, 255, 0);
// ----------------------------------

void setup() {
  pinMode(P_out, OUTPUT);
  digitalWrite(P_out, LOW);
  
  pinMode(Light_out, OUTPUT);
  digitalWrite(Light_out, LOW);

  Serial.begin(9600);

  // Apply static IP BEFORE WiFi.begin
  if (!WiFi.config(local_IP, gateway, subnet)) {
    Serial.println("Static IP Failed!");
  }

  WiFi.begin(ssid, password);

  Serial.println("Connecting to WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  server.begin();
}

void loop() {
  WiFiClient client = server.available();
  if (!client) return;

  Serial.println("Client connected");
  String req = client.readStringUntil('\r');
  Serial.print("Request: ");
  Serial.println(req);
  client.flush();

  if (req.indexOf("/on") != -1) {
    Serial.println("Deter System ON");
    sendDeterPage(client);
    gotSignal();
  } else if (req.indexOf("/lights") != -1) {
    Serial.println("Lights ON");
    sendLightPage(client);
    lightSignal();
  } else {
    Serial.println("Unknown request");
  }

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println("Connection: close\r\n");
  client.println("<!DOCTYPE HTML><html>");
  client.println("<h2>ESP8266 → Mega LED Control</h2>");
  client.println("<a href=\"/on\">Turn Deter System On</a><br>");
  client.println("<a href=\"/lights\"> Turn Lights On</a>");
  client.println("</html>");

  delay(1);
  Serial.println("Client disconnected");
}

void gotSignal() {
  Serial.println("Sending deter signal");
  digitalWrite(P_out, HIGH);
  delay(2000);
  digitalWrite(P_out, LOW);
}

void lightSignal() {
  Serial.println("Sending light signal");
  digitalWrite(Light_out, HIGH);
  delay(2000);
  digitalWrite(Light_out, LOW);
}

void sendLightPage(WiFiClient &client) {
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println("Connection: close\r\n");
  client.println("<html><body>");
  client.println("<h2>Lights turning on now</h2>");
  client.println("</body></html>");
}

void sendDeterPage(WiFiClient &client) {
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println("Connection: close\r\n");
  client.println("<html><body>");
  client.println("<h2>Deter system activating now</h2>");
  client.println("</body></html>");
}
