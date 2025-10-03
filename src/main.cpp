#include <PubSubClient.h>
#include <WiFi.h>
#include <DHT.h>

// --- Configurações de Rede ---
const char* ssid = "AMF-CORP";
const char* password = "@MF$4515";

// --- Configurações do MQTT ---
const char* mqtt_server = "test.mosquitto.org";
const int mqtt_port = 1883;

// --- Mapeamento de Pinos ---
#define DHTPIN 2     
#define SOIL_PIN 34   
#define RELAY_PIN 4  

// --- Configurações dos Sensores ---
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// --- LÓGICA DE CONTROLE: Define os limites ---
#define SOIL_HUMIDITY_THRESHOLD 30 
#define AIR_HUMIDITY_THRESHOLD 50  

// --- Variáveis Globais ---
WiFiClient espClient;
PubSubClient client(espClient);
long lastMsg = 0;
char msg[50];
bool pumpState = false; // Estado da bomba

// --- Tópicos MQTT ---
const char* temp_topic = "estufa/sensor/temperatura";
const char* air_humidity_topic = "estufa/sensor/umidade_ar";
const char* soil_humidity_topic = "estufa/sensor/umidade_solo";
const char* pump_command_topic = "estufa/atuador/bomba/comando"; 
const char* pump_state_topic = "estufa/atuador/bomba/estado";  

// --- Função para controlar e publicar o estado da bomba ---
void setPumpState(bool newState) {
  if (pumpState != newState) { 
    pumpState = newState;
    if (pumpState) {
      digitalWrite(RELAY_PIN, HIGH);
      client.publish(pump_state_topic, "LIGADA", true); 
      Serial.println(">>> BOMBA LIGADA <<<");
    } else {
      digitalWrite(RELAY_PIN, LOW); 
      client.publish(pump_state_topic, "DESLIGADA", true);
      Serial.println(">>> BOMBA DESLIGADA <<<");
    }
  }
}

// --- Função de Callback (quando recebe uma mensagem MQTT) ---
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Comando recebido no tópico: ");
  Serial.println(topic);
  String message;
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  if (String(topic) == pump_command_topic) {
    if (message == "1") {
      setPumpState(true);
    } else if (message == "0") {
      setPumpState(false);
    }
  }
}

// --- Função para reconectar ao MQTT Broker ---
void reconnect() {
  while (!client.connected()) {
    Serial.print("Tentando conectar ao MQTT...");
    if (client.connect("ESP32_Estufa_Client_Vitor")) { 
      Serial.println("conectado!");

      client.subscribe(pump_command_topic);
      Serial.print("Inscrito no tópico de comando: ");
      Serial.println(pump_command_topic);

      Serial.println("Publicando estado inicial como DESLIGADA.");
      client.publish(pump_state_topic, "DESLIGADA", true);
      pumpState = false;

    } else {
      Serial.print("falhou, rc=");
      Serial.print(client.state());
      Serial.println(" tentando novamente em 2 segundos");
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  dht.begin();

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado!");

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Publica a cada 3 segundos para não sobrecarregar o broker
  if (millis() - lastMsg > 3000) {
    lastMsg = millis();

    // Leitura dos sensores
    float temp = dht.readTemperature();
    float air_humidity = dht.readHumidity();
    int soil_raw = analogRead(SOIL_PIN);
   
    float soil_humidity = map(soil_raw, 4095, 1800, 0, 100);
    soil_humidity = constrain(soil_humidity, 0, 100); 

    if (isnan(temp) || isnan(air_humidity)) {
      Serial.println("Falha ao ler do sensor DHT!");
      return;
    }

    Serial.println("------------------------------------");
    Serial.printf("Temperatura: %.1f C\n", temp);
    Serial.printf("Umidade do Ar: %.1f %%\n", air_humidity);
    Serial.printf("Umidade do Solo: %.0f %%\n", soil_humidity);
    
    // --- LÓGICA DE ATIVAÇÃO AUTOMÁTICA ---
    if (soil_humidity > SOIL_HUMIDITY_THRESHOLD && air_humidity > AIR_HUMIDITY_THRESHOLD) {
      Serial.println("CONDIÇÕES CRÍTICAS ATINGIDAS! Ativando a bomba...");
      setPumpState(true);
    } else {
      if (pumpState == true) {
          Serial.println("CONDIÇÕES NORMALIZADAS! desligando a bomba...");
          setPumpState(false);
      }
    }

    // --- PUBLICAÇÃO MQTT ---
    snprintf(msg, 50, "%.1f", temp);
    client.publish(temp_topic, msg);

    snprintf(msg, 50, "%.1f", air_humidity);
    client.publish(air_humidity_topic, msg);
    
    snprintf(msg, 50, "%.0f", soil_humidity);
    client.publish(soil_humidity_topic, msg);

    Serial.println("Dados dos sensores publicados via MQTT.");
  }
}