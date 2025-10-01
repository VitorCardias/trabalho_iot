# Projeto Estufa Inteligente: Monitoramento e Controle IoT

Este repositório contém o código de um sistema completo para monitorar e controlar uma estufa de forma remota, utilizando sensores, atuadores e tecnologias de nuvem.

## 🚀 Como Funciona?

O sistema opera através de uma arquitetura desacoplada, onde cada componente tem uma responsabilidade clara. O fluxo de dados é o seguinte:

[ESP32] -> [Broker MQTT] -> [Ponte Python] -> [Cloudflare]
      |                |
      |                -> [Dashboard HTML]
      |                                   
      <------------------ (Comandos Manuais)

## 🧩 Componentes do Sistema

Aqui está uma explicação simples do que cada parte do projeto faz:

### 1️⃣ Firmware do ESP32 (.ino)
O cérebro do sistema, responsável por interagir com o mundo físico.
- **Lê os sensores:** Coleta dados de temperatura, umidade do ar (DHT11) e umidade do solo.
- **Ativa o atuador:** Possui uma lógica autônoma que liga um relé (conectado a uma bomba d'água) se a umidade do solo e do ar estiverem muito baixas.
- **Comunica com a nuvem:** Publica todas as leituras dos sensores e o estado do relé em um broker MQTT, e também fica "escutando" por comandos manuais.

### 2️⃣ Broker MQTT
Atua como o **centro de mensagens** do projeto.
- **Recebe os dados:** Todas as informações enviadas pelo ESP32 chegam primeiro aqui.
- **Distribui os dados:** Ele repassa as mensagens em tempo real para todos os clientes que estiverem interessados (inscritos nos tópicos), como a nossa ponte Python e o nosso dashboard.

### 3️⃣ Ponte em Python (.py)
Este script funciona como o **historiador** do projeto, garantindo que nenhum dado seja perdido.
- **Escuta o MQTT:** Ele se conecta ao broker e "ouve" todas as mensagens dos sensores publicadas pelo ESP32.
- **Formata os dados:** Transforma as informações recebidas em um formato JSON limpo.
- **Salva os dados:** Envia os dados formatados via HTTP POST para serem armazenados permanentemente na nuvem (Cloudflare).

### 4️⃣ Worker & KV na Cloudflare (.js)
Funciona como nosso **banco de dados e API na nuvem**, de forma gratuita e sem servidores.
- **Worker:** É um pequeno script que funciona como um "porteiro". Ele recebe os dados enviados pela ponte Python e os organiza.
- **KV (Key-Value Store):** É o banco de dados onde o Worker armazena cada leitura do sensor, criando um registro histórico de tudo o que aconteceu na estufa.

### 5️⃣ Dashboard Front-end (.html)
A **interface visual** do projeto, que permite ao usuário ver o que está acontecendo.
- **Visualização em tempo real:** Se conecta diretamente ao broker MQTT usando WebSockets.
- **Atualização instantânea:** Assim que o ESP32 envia um novo dado, o dashboard o exibe na tela sem a necessidade de recarregar a página.
- **Monitoramento de estado:** Mostra não apenas os sensores, mas também se a bomba d'água está LIGADA ou DESLIGADA.

## 🚀 Como Executar

1.  **Hardware:** Monte o circuito do ESP32 e carregue o código do arquivo `.ino`, atualizando as credenciais de Wi-Fi.
2.  **Cloudflare:** Crie o Worker e o banco de dados KV e atualize a URL no script Python.
3.  **Ponte:** Em um terminal, execute o script `ponte_mqtt.py`. Ele precisa ficar rodando para salvar os dados.
4.  **Dashboard:** Abra o arquivo `index.html` em qualquer navegador de internet.