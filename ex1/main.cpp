#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// --- WiFi & MQTT Config ---
const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqtt_server = "broker.hivemq.com";

WiFiClient espClient;
PubSubClient client(espClient);

// --- DHT11 Config ---
#define DHTPIN 18          
#define DHTTYPE DHT22     
DHT dht(DHTPIN, DHTTYPE);

int PotenPin = 34;
int ButtonPin = 14;
int buttonState = 0;
int lastButtonState = 0;
bool Sending = false;

// --- Timer Variables ---
unsigned long lastMsgTime = 0;
const long interval = 5000;

void setup_wifi() {
  delay(10);
  Serial.println("\n----------------------------------");
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { 
    delay(500); 
    Serial.print(".");
  }
  
  Serial.println("\nWiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  Serial.println("----------------------------------");
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (client.connect("B6716486")) {
      Serial.println("connected");

    } else { 
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000); 
    }
  }
}

void setup() {
  Serial.begin(115200);
  
  dht.begin();
  
  setup_wifi();

  client.setServer(mqtt_server, 1883);

  pinMode(ButtonPin, INPUT_PULLDOWN);
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop(); 

  buttonState = digitalRead(ButtonPin);
  if (buttonState != lastButtonState) {
    if (buttonState == HIGH) {
      Sending = !Sending;
      if (Sending == true){
        Serial.println("Sending");
      }
      else{
          Serial.println("StopSending");
      }
    }
    delay(50);
  }

  lastButtonState = buttonState;
  // --- Use millis() NOT delay()
  unsigned long now = millis();
  if (now - lastMsgTime >= interval) {
    lastMsgTime = now; // Reset Time

    float h = dht.readHumidity();
    float t = dht.readTemperature();
    float PotenValue = analogRead(PotenPin)/4095.0*3.3;
    
    // NaN = Not a Number
    if (isnan(h) || isnan(t)) {
      Serial.println("Failed to read from DHT sensor!");
      return;
    }

    // --- Update Serial Monitor ---
    Serial.print("Update Time: ");
    Serial.print(now / 1000);
    Serial.println(" s");
    
    Serial.print("Temperature: \t");
    Serial.print(t);
    Serial.println(" *C");
    
    Serial.print("Humidity: \t");
    Serial.print(h);
    Serial.println(" %");

    Serial.print("PotenValue: \t");
    Serial.print(PotenValue);
    Serial.println(" V");
    if (Sending){
      Serial.println("Sending");
    }
    else{
      Serial.println("StopSending");
    }
    Serial.println("----------------------------------");

    // --- Chang to String for MQTT ---
    char tempString[8];
    dtostrf(t, 1, 2, tempString); // float to string with 2 decimal
    
    char humString[8];
    dtostrf(h, 1, 2, humString);

    char potenString[8];
    dtostrf(PotenValue, 1, 2, potenString);
    // char potenString[8];
    // itoa(PotenValue, potenString, 10);

    if (Sending){
      client.publish("My/temp", tempString);
      client.publish("My/hum", humString);
      client.publish("My/poten", potenString); 
    }
  }
}//testttttt