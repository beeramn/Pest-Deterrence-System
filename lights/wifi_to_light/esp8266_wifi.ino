#include <ESP8266WiFi.h>

const char* ssid = "ECE449deco";
const char* password = "ece449$$";
int P_out = D2;

WiFiServer server(80);

void setup() {
  // init the  output pin
  pinMode(P_out, OUTPUT);
  digitalWrite(P_out, LOW);
  

  Serial.begin(9600);  // Communication with Mega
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
  Serial.print("Just begun ts");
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
    Serial.println("LED_ON");
    gotSignal();
  } else if (req.indexOf("/off") != -1) {
    Serial.println("LED_OFF");
  } else {
    Serial.println("Unknown request");
  }

  //send signal to the arduino that we have received a signal. 


  // Send a basic response so browser doesn't hang
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println("Connection: close\r\n");
  client.println("<!DOCTYPE HTML><html>");
  client.println("<h2>ESP8266 → Mega LED Control</h2>");
  client.println("<a href=\"/on\">Turn ON</a><br>");
  client.println("<a href=\"/off\">Turn OFF</a>");
  client.println("</html>");
  delay(1);
  Serial.println("Client disconnected");
}

void gotSignal(){
  Serial.print("Doubling and passing to the arduino");
  digitalWrite(P_out, HIGH);
  delay(2000);
  digitalWrite(P_out,LOW);

}