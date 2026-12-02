
#include <DHTesp.h>
#include <WiFi.h>
#include <PubSubClient.h>

#define PINO_DHT 15
#define PINO_SOLO 34
#define PINO_LUZ 35

#define LED_VENTILADOR 18
#define LED_IRRIGACAO 19

#define PINO_TRIG 5
#define PINO_ECHO 17

// Reservatorio virtual em centimetros
#define ALTURA_RESERVATORIO 100.0
#define DISTANCIA_CHEIO 5.0

// Limites de automacao
#define LIMITE_TEMPERATURA 30.0
#define LIMITE_SOLO 35
#define NIVEL_MINIMO_AGUA 20

// Wi-Fi do Wokwi
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_SENHA = "";

// Broker MQTT publico para testes
const char* MQTT_SERVER = "broker.emqx.io";
const int MQTT_PORT = 1883;

// IMPORTANTE: troque "estufa_vitor_4827"
// por um identificador exclusivo seu.
const char* MQTT_BASE = "estufita_del_guris_67_";

DHTesp dht;
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

bool modoAutomatico = true;
bool comandoVentilacao = false;
bool comandoIrrigacao = false;

bool ventilacao = false;
bool irrigacao = false;

bool sensorAguaValido = false;
bool sensorClimaValido = false;
bool aguaDisponivel = false;
bool soloSeco = false;

int nivelAgua = -1;
int umidadeSolo = 0;
int luminosidade = 0;

float temperatura = NAN;
float umidadeAr = NAN;
float distancia = -1;

unsigned long ultimaLeitura = 0;
unsigned long ultimaTentativaMQTT = 0;

String topico(const char* nome) {
  return String(MQTT_BASE) + "/" + nome;
}

// 1. CONEXAO WI-FI

void conectarWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  Serial.print("Conectando ao Wi-Fi");

  WiFi.begin(WIFI_SSID, WIFI_SENHA, 6);

  int tentativas = 0;

  while (WiFi.status() != WL_CONNECTED &&
         tentativas < 30) {
    delay(500);
    Serial.print(".");
    tentativas++;
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Wi-Fi conectado!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Falha no Wi-Fi!");
  }
}

// 2. SENSOR DO RESERVATORIO

float medirDistancia() {
  digitalWrite(PINO_TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(PINO_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PINO_TRIG, LOW);

  long duracao = pulseIn(PINO_ECHO, HIGH, 30000);

  if (duracao == 0) {
    return -1;
  }

  return duracao * 0.0343 / 2.0;
}

int calcularNivelAgua(float d) {
  float percentual =
    ((ALTURA_RESERVATORIO - d) /
    (ALTURA_RESERVATORIO - DISTANCIA_CHEIO))
    * 100.0;

  return constrain((int)round(percentual), 0, 100);
}

// 3. AUTOMACAO E SEGURANCA

void atualizarAutomacao() {
  if (modoAutomatico) {
    ventilacao = sensorClimaValido &&
                 temperatura > LIMITE_TEMPERATURA;

    irrigacao = soloSeco && aguaDisponivel;
  } else {
    ventilacao = comandoVentilacao &&
                 sensorClimaValido;

    // Mesmo no modo manual, nunca irrigar sem agua
    irrigacao = comandoIrrigacao &&
                aguaDisponivel;
  }

  digitalWrite(LED_VENTILADOR,
               ventilacao ? HIGH : LOW);

  digitalWrite(LED_IRRIGACAO,
               irrigacao ? HIGH : LOW);
}

// 4. RECEBER COMANDOS MQTT

void receberMensagem(char* topic,
                     byte* payload,
                     unsigned int length) {

  String mensagem = "";

  for (unsigned int i = 0; i < length; i++) {
    mensagem += (char)payload[i];
  }

  mensagem.trim();

  String assunto = String(topic);

  Serial.print("MQTT recebido: ");
  Serial.print(assunto);
  Serial.print(" = ");
  Serial.println(mensagem);

  if (assunto == topico("comando/modo")) {
    if (mensagem == "AUTO") {
      modoAutomatico = true;
    } else if (mensagem == "MANUAL") {
      modoAutomatico = false;
      comandoVentilacao = false;
      comandoIrrigacao = false;
    }
  }

  if (assunto == topico("comando/ventilacao") &&
      !modoAutomatico) {
    if (mensagem == "ON") {
      comandoVentilacao = true;
    } else if (mensagem == "OFF") {
      comandoVentilacao = false;
    }
  }

  if (assunto == topico("comando/irrigacao") &&
      !modoAutomatico) {
    if (mensagem == "ON") {
      comandoIrrigacao = true;
    } else if (mensagem == "OFF") {
      comandoIrrigacao = false;
    }
  }

  atualizarAutomacao();
}

// 5. CONEXAO MQTT

void conectarMQTT() {
  if (mqtt.connected() ||
      WiFi.status() != WL_CONNECTED) {
    return;
  }

  String clientId = String(MQTT_BASE) +
                    "_esp32_" +
                    String((uint32_t)ESP.getEfuseMac(), HEX);

  Serial.print("Conectando ao MQTT... ");

  if (mqtt.connect(clientId.c_str())) {
    Serial.println("CONECTADO!");

    String tModo = topico("comando/modo");
    String tVent = topico("comando/ventilacao");
    String tIrr = topico("comando/irrigacao");

    mqtt.subscribe(tModo.c_str());
    mqtt.subscribe(tVent.c_str());
    mqtt.subscribe(tIrr.c_str());

    Serial.println("Topicos de comando inscritos.");
  } else {
    Serial.print("Falha MQTT, codigo: ");
    Serial.println(mqtt.state());
  }
}

// 6. LEITURA DOS SENSORES

void lerSensores() {
  TempAndHumidity clima = dht.getTempAndHumidity();

  temperatura = clima.temperature;
  umidadeAr = clima.humidity;

  sensorClimaValido =
    !isnan(temperatura) &&
    !isnan(umidadeAr);

  int leituraSolo = analogRead(PINO_SOLO);
  int leituraLuz = analogRead(PINO_LUZ);

  umidadeSolo = constrain(
    map(leituraSolo, 0, 4095, 0, 100),
    0, 100
  );

  luminosidade = constrain(
    map(leituraLuz, 0, 4095, 0, 100),
    0, 100
  );

  distancia = medirDistancia();

  sensorAguaValido =
    distancia >= DISTANCIA_CHEIO &&
    distancia <= ALTURA_RESERVATORIO;

  nivelAgua = -1;

  if (sensorAguaValido) {
    nivelAgua = calcularNivelAgua(distancia);
  }

  soloSeco = umidadeSolo < LIMITE_SOLO;

  aguaDisponivel =
    sensorAguaValido &&
    nivelAgua > NIVEL_MINIMO_AGUA;

  atualizarAutomacao();
}

// 7. ENVIAR DADOS MQTT

void publicarDados() {
  if (!mqtt.connected()) {
    return;
  }

  String dados = "{";

  dados += "\"temperatura\":";
  dados += sensorClimaValido ?
           String(temperatura, 1) : "null";

  dados += ",\"umidade_ar\":";
  dados += sensorClimaValido ?
           String(umidadeAr, 1) : "null";

  dados += ",\"umidade_solo\":";
  dados += String(umidadeSolo);

  dados += ",\"luminosidade\":";
  dados += String(luminosidade);

  dados += ",\"nivel_agua\":";
  dados += sensorAguaValido ?
           String(nivelAgua) : "null";

  dados += ",\"ventilacao\":";
  dados += ventilacao ? "true" : "false";

  dados += ",\"irrigacao\":";
  dados += irrigacao ? "true" : "false";

  dados += ",\"modo\":\"";
  dados += modoAutomatico ? "AUTO" : "MANUAL";
  dados += "\"";

  dados += ",\"agua_disponivel\":";
  dados += aguaDisponivel ? "true" : "false";

  dados += "}";

  String destino = topico("dados");

  bool enviado = mqtt.publish(
    destino.c_str(),
    dados.c_str()
  );

  if (enviado) {
    Serial.println("Dados enviados via MQTT:");
    Serial.println(dados);
  } else {
    Serial.println("Falha ao publicar dados MQTT!");
  }
}

// 8. MONITOR SERIAL

void mostrarMonitor() {
  Serial.println();
  Serial.println("========== SENSORES ==========");

  if (sensorClimaValido) {
    Serial.print("Temperatura: ");
    Serial.print(temperatura, 1);
    Serial.println(" C");

    Serial.print("Umidade do ar: ");
    Serial.print(umidadeAr, 1);
    Serial.println(" %");
  } else {
    Serial.println("ERRO: Sensor DHT22!");
  }

  Serial.print("Umidade do solo: ");
  Serial.print(umidadeSolo);
  Serial.println(" %");

  Serial.print("Luminosidade simulada: ");
  Serial.print(luminosidade);
  Serial.println(" %");

  if (sensorAguaValido) {
    Serial.print("Nivel do reservatorio: ");
    Serial.print(nivelAgua);
    Serial.println(" %");
  } else {
    Serial.println("ERRO: Sensor de agua!");
  }

  Serial.println("========== AUTOMACAO ==========");

  Serial.print("Modo: ");
  Serial.println(
    modoAutomatico ? "AUTOMATICO" : "MANUAL"
  );

  Serial.print("Ventilacao: ");
  Serial.println(
    ventilacao ? "LIGADA" : "DESLIGADA"
  );

  Serial.print("Irrigacao: ");
  Serial.println(
    irrigacao ? "LIGADA" : "DESLIGADA"
  );

  Serial.println("=========== ALERTAS ===========");

  bool existeAlerta = false;

  if (!sensorClimaValido) {
    Serial.println("ALERTA: Falha no DHT22!");
    existeAlerta = true;
  } else if (temperatura > LIMITE_TEMPERATURA) {
    Serial.println("ALERTA: Temperatura elevada!");
    existeAlerta = true;
  }

  if (soloSeco) {
    Serial.println("ALERTA: Solo seco!");
    existeAlerta = true;
  }

  if (!sensorAguaValido) {
    Serial.println("ALERTA: Falha no sensor de agua!");
    existeAlerta = true;
  } else if (!aguaDisponivel) {
    Serial.println("ALERTA: Reservatorio com pouca agua!");
    existeAlerta = true;
  }

  if (!aguaDisponivel &&
      (soloSeco || comandoIrrigacao)) {
    Serial.println("IRRIGACAO BLOQUEADA!");
  }

  if (!existeAlerta) {
    Serial.println("Sistema funcionando normalmente.");
  }

  Serial.println("===============================");
}

// 9. INICIALIZACAO

void setup() {
  Serial.begin(115200);

  dht.setup(PINO_DHT, DHTesp::DHT22);

  pinMode(PINO_SOLO, INPUT);
  pinMode(PINO_LUZ, INPUT);

  pinMode(LED_VENTILADOR, OUTPUT);
  pinMode(LED_IRRIGACAO, OUTPUT);

  pinMode(PINO_TRIG, OUTPUT);
  pinMode(PINO_ECHO, INPUT);

  digitalWrite(LED_VENTILADOR, LOW);
  digitalWrite(LED_IRRIGACAO, LOW);
  digitalWrite(PINO_TRIG, LOW);

  analogReadResolution(12);

  Serial.println("=== ESTUFA INTELIGENTE IoT ===");

  conectarWiFi();

  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setCallback(receberMensagem);
  mqtt.setBufferSize(512);

  lerSensores();

  Serial.println("Sistema inicializado!");
}

// 10. EXECUCAO PRINCIPAL

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    conectarWiFi();
  }

  if (!mqtt.connected() &&
      WiFi.status() == WL_CONNECTED &&
      (ultimaTentativaMQTT == 0 ||
       millis() - ultimaTentativaMQTT >= 5000)) {

    ultimaTentativaMQTT = millis();
    conectarMQTT();
  }

  if (mqtt.connected()) {
    mqtt.loop();
  }

  if (millis() - ultimaLeitura >= 2000) {
    ultimaLeitura = millis();

    lerSensores();
    mostrarMonitor();
    publicarDados();
  }

  delay(10);
}
