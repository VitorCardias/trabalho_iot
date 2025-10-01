import paho.mqtt.client as mqtt
import requests
import re
import time

# --- Configurações ---
MQTT_BROKER = "test.mosquitto.org"
MQTT_PORT = 1883
# Usamos um wildcard (+) para nos inscrevermos em todos os tópicos de sensores de uma só vez
MQTT_TOPIC_SENSORS = "estufa/sensor/+" 
CLOUDFLARE_WORKER_URL = "https://receptor-iot-estufa.vitorserracardias2.workers.dev/"

# Função que será chamada quando o cliente se conectar ao broker
def on_connect(client, userdata, flags, rc):
    if rc == 0:
        print("Conectado ao Broker MQTT com sucesso!")
        client.subscribe(MQTT_TOPIC_SENSORS)
        print(f"Inscrito no tópico wildcard: {MQTT_TOPIC_SENSORS}")
    else:
        print(f"Falha ao conectar, código de retorno: {rc}")

# Função que será chamada toda vez que uma mensagem chegar
def on_message(client, userdata, msg):
    # O tópico nos diz qual é o sensor, e o payload é apenas o valor
    topic = msg.topic
    payload = msg.payload.decode("utf-8")
    
    print(f"\nMensagem recebida no tópico '{topic}': {payload}")

    # Extrai o nome do sensor do tópico. Ex: 'estufa/sensor/temperatura' -> 'temperatura'
    try:
        sensor_name = topic.split('/')[-1]
        sensor_value = float(payload)
    except (IndexError, ValueError) as e:
        print(f"  -> Erro: Não foi possível processar a mensagem. Tópico ou payload inválido. {e}")
        return

    # Monta o JSON para enviar para o Cloudflare
    dado_para_enviar = {
        "sensor": sensor_name,
        "valor": sensor_value
    }

    # Envia para o Worker
    try:
        print(f"Enviando para Cloudflare: {dado_para_enviar}")
        response = requests.post(CLOUDFLARE_WORKER_URL, json=dado_para_enviar)
        
        if response.status_code == 200:
            print(f"  -> Sucesso! Resposta: {response.text}")
        else:
            print(f"  -> Erro! Status: {response.status_code}, Resposta: {response.text}")
    
    except requests.exceptions.RequestException as e:
        print(f"  -> Erro de conexão ao enviar para o Cloudflare: {e}")

# --- Execução Principal ---
client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION1)
client.on_connect = on_connect
client.on_message = on_message

try:
    client.connect(MQTT_BROKER, MQTT_PORT, 60)
except Exception as e:
    print(f"Não foi possível conectar ao broker MQTT: {e}")
    exit()

client.loop_forever()