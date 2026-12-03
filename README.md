# Estufa Inteligente IoT

Projeto de uma estufa inteligente baseada em ESP32. O firmware lê sensores de clima, umidade do solo, luminosidade e nível de água; aciona saídas que representam ventilação e irrigação; publica as leituras via MQTT; e recebe comandos do aplicativo feito no MIT App Inventor.

> **Escopo:** o circuito fornecido é uma simulação para Wokwi. Os LEDs representam ventilador e bomba, e o potenciômetro representa o sensor de umidade do solo. Para montagem física, consulte a seção [Adaptação para hardware real](#adaptação-para-hardware-real).

## Identificação do projeto

- **Título:** Estufa Inteligente IoT
- **Integrantes:** Alberto Ucker Parker e Vitor Manoel Mascarenhas Borba.
- **Modalidade:** projeto digital simulado no Wokwi, com ESP32 virtual e aplicativo complementar feito no MIT App Inventor.

## Conferência dos requisitos da proposta

| Requisito | Situação no projeto | O que falta para a entrega |
|---|---|---|
| Identificação (título e integrantes) | Título incluído | Preencher os nomes dos integrantes acima. |
| Descrição, objetivo e utilidade | Descritos neste README | Nenhuma alteração necessária. |
| Componentes e ferramentas | Componentes, pinos, bibliotecas, Wokwi, MQTT e App Inventor documentados | Nenhuma alteração necessária. |
| Funcionamento | Regras automáticas, modo manual, comunicação MQTT e proteções explicados | Nenhuma alteração necessária. |
| Código-fonte (sketch) | Está no arquivo `sketch.ino`, identificado e explicado neste documento | Enviar o arquivo junto com o README/documento. |
| Evidências | Duas capturas incluídas abaixo a partir de `imgs/apk.jpg` e `imgs/wokwi.png`. | Nenhuma; as imagens já estão na pasta do projeto. |
| URL pública do simulador | Link Wokwi informado na seção de execução | Abrir em janela anônima e confirmar que não exige login/permissão; se necessário, ajustar a visibilidade do projeto e atualizar o link. |

> A proposta pede um documento. Este README reúne as informações exigidas; confirme se o professor aceita Markdown como documento ou exporte/converta para PDF antes de enviar no Blackboard. Para o projeto digital, entregue também a URL pública do Wokwi. O link está registrado, mas seu acesso anônimo ainda precisa ser validado manualmente no navegador.

## Evidências do projeto

As duas capturas abaixo registram o aplicativo e a simulação Wokwi em execução.

### Evidência 1 — Aplicativo Android conectado ao MQTT

A captura mostra a tela da estufa no app, a conexão MQTT, as leituras exibidas e os controles de modo, irrigação e ventilação. No momento do registro, o modo está manual e as saídas estão desligadas.

![Aplicativo Android da estufa conectado ao MQTT](imgs/apk.jpg)

### Evidência 2 — Simulação Wokwi e proteção da irrigação

A captura mostra o circuito ESP32 no Wokwi e o Monitor Serial. Nesse registro, o sensor de água aparece inválido e o sistema sinaliza solo seco e irrigação bloqueada, demonstrando que a saída não é acionada sem uma leitura válida do reservatório.

![Circuito Wokwi e Monitor Serial mostrando irrigação bloqueada por falha no sensor de água](imgs/wokwi.png)
## Conteúdo do projeto

- `sketch.ino` — firmware Arduino/C++ para ESP32.
- `diagram.json` — componentes, pinos e ligações do circuito Wokwi.
- `libraries.txt` — bibliotecas adicionais que o Wokwi instala para compilar o firmware.
- `wokwi-project.txt` — link do projeto publicado no Wokwi.
- `app/Estufa_Inteligente_IoT.aia` — fonte editável do projeto MIT App Inventor (blocos e telas).
- `app/Estufa_Inteligente_IoT.apk` — aplicativo Android já compilado.

## Descrição, objetivo e utilidade

O projeto simula uma estufa que acompanha temperatura e umidade do ar, umidade do solo, luminosidade e nível de água do reservatório. Seu objetivo é demonstrar como sensores, regras de automação, atuadores e comunicação IoT podem ajudar a manter condições adequadas para plantas. Na aplicação prática, a ventilação ajuda a responder ao calor e a irrigação atende ao solo seco, respeitando o nível mínimo do reservatório para evitar acionar a bomba sem água. No simulador, LEDs representam os atuadores e permitem observar as decisões do sistema.
## Como o sistema funciona

O ESP32 conecta-se à rede `Wokwi-GUEST`, lê os sensores a cada 2 segundos e imprime os valores e estados no Monitor Serial. Quando há conexão com a Internet, conecta-se ao broker MQTT público `broker.emqx.io` (porta TCP 1883), publica os dados e ouve comandos. O aplicativo e o ESP32 precisam usar o mesmo broker e o mesmo identificador de tópicos.

### Regras de automação

- **Modo AUTO (inicial):** liga ventilação se a temperatura for maior que 30 °C; liga irrigação se a umidade do solo for menor que 35% e houver água disponível.
- **Modo MANUAL:** os botões do app solicitam ligar ou desligar ventilação e irrigação.
- A ventilação é bloqueada se a leitura do DHT22 for inválida.
- A irrigação é sempre bloqueada quando o sensor ultrassônico não fornece um nível válido ou o reservatório está em 20% ou menos, inclusive no modo manual.
- O LED verde ligado ao GPIO 19 representa irrigação; o LED azul ligado ao GPIO 18 representa ventilação.

Os limites são constantes no início de `sketch.ino`: `LIMITE_TEMPERATURA`, `LIMITE_SOLO` e `NIVEL_MINIMO_AGUA`. A medição do solo e da luz é uma escala simulada de 0 a 100 derivada da leitura analógica, não uma calibração de sensor físico.

## Código-fonte (sketch)

O arquivo `sketch.ino` é o sketch executado pelo ESP32 virtual. No `setup()`, inicializa Serial, sensores, pinos, Wi-Fi e MQTT. A cada ciclo, `loop()` mantém as conexões, recebe comandos e, a cada dois segundos, lê os sensores, aplica as regras de AUTO/MANUAL, atualiza os LEDs, imprime estados e publica um JSON. As funções de conexão cuidam de Wi-Fi e MQTT; `lerSensores()` e `medirDistancia()` coletam e calculam leituras; `atualizarAutomacao()` decide as saídas com as proteções; `receberMensagem()` interpreta os comandos; `publicarDados()` envia telemetria; e `mostrarMonitor()` apresenta estados e alertas no Serial.
## Ligações do circuito Wokwi

| Componente | Ligação no ESP32 | Função simulada |
|---|---|---|
| DHT22 SDA | GPIO 15 | Temperatura e umidade do ar |
| Potenciômetro SIG | GPIO 34 | Umidade do solo |
| Sensor fotoresistor AO | GPIO 35 | Luminosidade |
| HC-SR04 TRIG | GPIO 5 | Pulso de medição do reservatório |
| HC-SR04 ECHO | GPIO 17 | Retorno da medição |
| LED azul (com resistor de 220 Ω) | GPIO 18 | Ventilação |
| LED verde (com resistor de 220 Ω) | GPIO 19 | Irrigação |
| Sensores VCC/GND | 3V3/5V e GND conforme `diagram.json` | Alimentação |

O nível do reservatório é calculado a partir da distância medida: o código considera altura de 100 cm e distância de 5 cm como reservatório cheio. O valor publicado é `null` quando a distância está fora do intervalo reconhecido.

## Executar no Wokwi

1. Abra [o projeto Wokwi](https://wokwi.com/projects/481791613595354113). Antes da entrega, teste esse link em uma janela anônima: ele deve abrir sem depender da conta do criador. Se não abrir, ajuste o compartilhamento no Wokwi e substitua o link por uma URL pública. Se quiser sua própria cópia, crie um projeto ESP32 novo no Wokwi e importe/adicione `diagram.json`, `sketch.ino` e `libraries.txt` (ou copie o código para o editor e reproduza as ligações do diagrama).
2. Confirme a placa ESP32 DevKit e as dependências da seção [Bibliotecas](#bibliotecas).
3. Inicie a simulação pelo botão verde **Start Simulation**.
4. Abra o **Serial Monitor** a 115200 baud. As mensagens mostram a conexão Wi-Fi, conexão MQTT, leituras, automação, alertas e JSON publicado.
5. Interaja com os controles dos componentes durante a simulação: altere a temperatura do DHT22, gire o potenciômetro, ajuste a luminosidade e a distância do HC-SR04. Os nomes e controles visíveis podem variar com a interface do Wokwi.

O Wokwi fornece a rede `Wokwi-GUEST` usada no código. O acesso ao broker público depende de conexão externa e disponibilidade do broker. Se a rede estiver indisponível, as leituras locais e os LEDs ainda podem ser observados no simulador, mas o aplicativo não receberá dados nem poderá enviar comandos.

### Roteiro detalhado de testes no simulador

Os testes abaixo descrevem entradas, condições que precisam estar verdadeiras e o resultado esperado. O firmware lê e atualiza as saídas a cada 2 segundos. Para cada teste, observe o LED azul (ventilação, GPIO 18), o LED verde (irrigação, GPIO 19), o Monitor Serial a 115200 baud e, quando conectado, os campos no app ou a mensagem MQTT em `/dados`.

#### 1. Ventilação no modo automático

1. Inicie a simulação; o sistema começa em `AUTO`.
2. No controle do DHT22, ajuste a temperatura para **acima de 30 °C** (por exemplo, 31 °C). Com leitura válida, `ventilacao` deve ficar `true` e o LED azul deve acender.
3. Ajuste para **30 °C exatamente** ou menos. Como a condição do código é `temperatura > 30`, a ventilação deve desligar.
4. A umidade do ar não participa dessa regra: variar só a umidade não deve ligar/desligar a ventilação.
5. Com leitura inválida do DHT22, a ventilação fica desligada mesmo se a última temperatura válida era alta; no Serial aparece erro do DHT22 e no JSON temperatura/umidade do ar são `null`.

#### 2. Irrigação no modo automático

1. Ajuste o HC-SR04 para dar uma leitura válida de reservatório **acima de 20%**. No modelo do código, distâncias menores significam mais água (5 cm corresponde a cheio; 100 cm a vazio).
2. Gire o potenciômetro até a leitura de umidade do solo ficar **abaixo de 35%**. Com `nivel_agua > 20`, sensor de água válido e solo seco, `irrigacao` deve ser `true` e o LED verde acende.
3. Faça o solo chegar a **35% exatamente** ou passar disso. Como a condição é `umidadeSolo < 35`, a irrigação desliga.
4. Deixe o solo seco e reduza o nível do reservatório para **20% ou menos**. A irrigação deve desligar/bloquear apesar do solo seco. O Serial informa pouca água e pode mostrar `IRRIGACAO BLOQUEADA!`.
5. Para testar leitura inválida de água, configure distância menor que 5 cm, maior que 100 cm ou sem retorno do eco. `nivel_agua` deve ser `null`, `agua_disponivel` falso e a irrigação bloqueada.
6. O limite de água usa comparação estrita `nivelAgua > 20`: nível exatamente 20% não basta para irrigar. A conversão do ultrassônico para percentual arredonda o resultado, então teste níveis claramente acima e abaixo para evitar dúvida de arredondamento.

#### 3. Modo manual e proteções

Os comandos manuais só controlam as saídas depois de mudar para `MANUAL` pelo app ou publicar `MANUAL` em `estufita_del_guris_67_/comando/modo`.

1. Publique `MANUAL`. Ao receber essa troca, o firmware zera os pedidos manuais de ventilação e irrigação; os dois LEDs ficam desligados até novo comando (as proteções dos sensores continuam valendo).
2. Publique `ON` em `/comando/ventilacao`: com o DHT22 válido, ventilação liga. Publique `OFF`: desliga. Se o DHT22 for inválido, `ON` não consegue ligar a ventilação.
3. Publique `ON` em `/comando/irrigacao`: com sensor de água válido e nível acima de 20%, irrigação liga mesmo que o solo esteja úmido. Publique `OFF`: desliga.
4. Repita `ON` de irrigação com nível de água em 20% ou menos ou leitura inválida. A irrigação deve continuar desligada: a proteção de falta de água vale também em manual.
5. Publique `AUTO`. Os pedidos manuais são substituídos pelo resultado das condições automáticas: ventilação depende de temperatura acima de 30 °C; irrigação depende simultaneamente de solo abaixo de 35% e água acima de 20% válida.

No app, use os botões **Modo automático**, **Modo manual**, **Ligar/Desligar irrigação** e **Ligar/Desligar ventilação** para enviar esses mesmos comandos. Aguarde a atualização MQTT/telemetria e confira o estado do LED e do campo correspondente no app.

#### 4. Leituras que não acionam diretamente as saídas

- Varie o fotoresistor e confirme que `luminosidade` muda no Serial/app/JSON. A luminosidade é monitorada, mas não participa de nenhuma regra de acionamento neste firmware.
- Varie a umidade do ar do DHT22: ela é publicada e mostrada no app, mas não altera as saídas.
- No modo automático, comandos `ON`/`OFF` de ventilação e irrigação não são aplicados enquanto o modo permanecer `AUTO`; primeiro selecione `MANUAL`.

#### 5. O que conferir em cada interface

- **LEDs:** azul/GPIO 18 é ventilação; verde/GPIO 19 é irrigação.
- **Monitor Serial:** imprime leituras, modo, estados, alertas e, após conectar MQTT, o JSON enviado. As leituras são atualizadas aproximadamente a cada dois segundos.
- **App MIT App Inventor:** mostra conexão MQTT, sensores, nível do reservatório, modo e estados; botões enviam comandos.
- **Cliente MQTT opcional:** assine `estufita_del_guris_67_/dados` e publique `AUTO`/`MANUAL` em `estufita_del_guris_67_/comando/modo`, `ON`/`OFF` em `estufita_del_guris_67_/comando/ventilacao` e `ON`/`OFF` em `estufita_del_guris_67_/comando/irrigacao`.

Se Wi-Fi ou broker estiverem indisponíveis, ainda é possível testar a lógica automática localmente pelos LEDs e pelo Serial; o app e os comandos remotos dependem do MQTT.
## Aplicativo MIT App Inventor

A pasta `app/` contém dois formatos diferentes:

- **`.apk`** é o pacote instalável em Android. Transfira-o para o telefone e instale-o, autorizando instalação de fontes desconhecidas apenas se o Android pedir. Como é um arquivo distribuído fora da loja, instale somente se confiar na origem deste projeto.
- **`.aia`** é o arquivo-fonte do MIT App Inventor, não um aplicativo instalável. No [MIT App Inventor](https://ai2.appinventor.mit.edu/), entre em **Projects → Import project (.aia) from my computer**, escolha o `.aia` e edite os blocos/telas. Para gerar outro APK, use **Build → Android App (.apk)**.

Para testar no telefone, instale o APK e mantenha telefone e simulador conectados à Internet. O aplicativo indica o estado MQTT, apresenta temperatura, umidade do ar e do solo, luminosidade, reservatório, ventilação, irrigação e modo. Os botões de modo e de ligar/desligar enviam comandos MQTT. Se estiver usando o app compilado, pode ser necessário permitir sua instalação manual. O projeto foi fornecido como APK Android; para iPhone, use a opção de teste/distribuição iOS disponível na conta e no App Inventor, se compatível com os componentes usados, ou acompanhe o MQTT com um cliente iOS. O APK não é instalável no iPhone.

> **Identificador compartilhado:** o firmware e os blocos do app atualmente usam `estufita_del_guris_67_` nos tópicos, e devem permanecer iguais. Esse prefixo está embutido nos blocos do `.aia`; se você alterar o `MQTT_BASE` do firmware, altere também os textos de tópicos no App Inventor e gere um novo APK. O broker é público e não oferece isolamento por senha neste projeto. Escolha um prefixo exclusivo para evitar colisões e não use esse canal para controlar equipamentos reais.

## MQTT: tópicos e formato dos dados

Prefixo atual: `estufita_del_guris_67_`.

| Direção | Tópico | Conteúdo |
|---|---|---|
| ESP32 → app | `estufita_del_guris_67_/dados` | JSON das leituras e estados |
| App → ESP32 | `estufita_del_guris_67_/comando/modo` | `AUTO` ou `MANUAL` |
| App → ESP32 | `estufita_del_guris_67_/comando/ventilacao` | `ON` ou `OFF` |
| App → ESP32 | `estufita_del_guris_67_/comando/irrigacao` | `ON` ou `OFF` |

Exemplo publicado:

```json
{"temperatura":21.4,"umidade_ar":55.0,"umidade_solo":42,"luminosidade":60,"nivel_agua":80,"ventilacao":false,"irrigacao":false,"modo":"AUTO","agua_disponivel":true}
```

Quando o sensor climático ou o sensor de água é inválido, seu campo correspondente é `null`. O monitoramento pode ser testado com um cliente MQTT (por exemplo, MQTTX ou MQTT Explorer): conecte ao host `broker.emqx.io`, porta `1883`, transporte MQTT TCP sem TLS, assine o tópico `/dados` e publique comandos nos três tópicos de comando. Use o prefixo completo acima. Como o broker é público, qualquer pessoa que conheça o tópico pode publicar nele; mantenha o prefixo exclusivo.

## Bibliotecas

| Biblioteca | Uso |
|---|---|
| `DHT sensor library for ESPx` (DHTesp) | Leitura do DHT22 no ESP32 (`DHTesp.h`). |
| `PubSubClient` | Cliente MQTT para publicar leituras e receber comandos (`PubSubClient.h`). |
| `WiFi` / `WiFiClient` | Conexão à rede Wi-Fi e transporte TCP; fazem parte do core ESP32 para Arduino (`WiFi.h`). |
| `Adafruit Unified Sensor` | Dependência listada no projeto Wokwi para a família de bibliotecas de sensores Adafruit. |

No Wokwi, `libraries.txt` solicita as bibliotecas externas. Para compilar fora do Wokwi, instale o pacote de placa **ESP32 by Espressif Systems** no Arduino IDE, selecione uma placa compatível (por exemplo, ESP32 Dev Module), instale `DHT sensor library for ESPx` e `PubSubClient` pelo Library Manager e abra/compile o `sketch.ino`. A biblioteca Adafruit Unified Sensor está listada pelo projeto; instale-a também caso o gerenciador de bibliotecas indique que falta uma dependência.

## Outras maneiras de testar

- **Wokwi + app Android:** simulação e interface móvel juntas, usando o broker público pela Internet.
- **Wokwi + cliente MQTT para computador/telefone:** assine `/dados` e publique comandos nos tópicos de comando, sem instalar o app.
- **Serial Monitor:** confira valores calculados, alertas, falhas, mensagens de conexão e JSON mesmo sem usar a interface do app.
- **Arduino IDE + ESP32 físico:** grave o firmware no dispositivo e use sensores reais conforme as notas abaixo. A rede Wi-Fi e o broker precisam estar acessíveis.
- **Outro simulador IoT:** é possível reproduzir a lógica em outro simulador que ofereça ESP32, entradas analógicas, DHT22 e HC-SR04, mas será preciso montar novamente o circuito, instalar as mesmas bibliotecas e verificar se o simulador fornece acesso à rede/MQTT. O `diagram.json` é específico do Wokwi, não um formato universal.

## Adaptação para hardware real

O projeto atual não foi calibrado nem validado para uma instalação física. Antes de ligar hardware:

- O pino **ECHO** do HC-SR04 costuma operar em 5 V; o ESP32 usa GPIOs de 3,3 V e não é tolerante a 5 V. Use divisor resistivo ou conversor de nível lógico no ECHO. Não conecte ECHO diretamente ao GPIO 17.
- Não alimente bomba ou ventilador pelos GPIOs nem pelos LEDs. Use estágio de potência apropriado (por exemplo, MOSFET/driver ou módulo de relé devidamente dimensionado), fonte adequada, proteção contra corrente de retorno para cargas indutivas e aterramento comum conforme o circuito escolhido.
- Confira a tensão de saída dos sensores antes de conectá-los às entradas do ESP32. Sensores resistivos de solo precisam de condicionamento e calibração; o percentual atual é apenas um mapeamento linear bruto de 0–4095 para 0–100.
- O DHT22 deve ser ligado com alimentação e pull-up apropriados para o módulo utilizado. As entradas analógicas GPIO 34 e 35 são somente de entrada, o que é adequado para estas leituras.
- O código usa as credenciais abertas `Wokwi-GUEST` e broker MQTT público sem autenticação/TLS, adequado para demonstração. Para uso real, configure Wi-Fi e um broker privado com autenticação e proteção de transporte.

## Solução de problemas

- **Não aparece Wi-Fi conectado:** no Wokwi, confirme que o sketch está rodando e que usa `Wokwi-GUEST` com senha vazia. Fora do Wokwi, troque SSID e senha por uma rede disponível.
- **Wi-Fi funciona, MQTT não:** confirme acesso à Internet, host/porta do broker e disponibilidade do serviço. O código tenta novamente a cada 5 segundos.
- **App conectado, mas sem dados/ações:** confirme que app e firmware usam exatamente o mesmo prefixo e os mesmos nomes de tópicos, e veja o Serial Monitor para eventos MQTT.
- **LED não acende em AUTO:** confira condições: temperatura estritamente maior que 30 °C para ventilação; solo abaixo de 35% e água acima de 20%, com sensor de água válido, para irrigação.
- **Reservatório mostra erro:** verifique TRIG no GPIO 5, ECHO no 17, alimentação e distância reconhecida entre 5 e 100 cm.
- **Erros de compilação por biblioteca:** confira placa ESP32 selecionada, core ESP32 instalado e bibliotecas da lista acima.

## Resumo rápido

1. Inicie a simulação Wokwi.
2. Acompanhe o Monitor Serial a 115200 baud.
3. Abra o APK Android ou importe o `.aia` no MIT App Inventor.
4. Use o mesmo prefixo MQTT no firmware e no app.
5. Modifique sensores no simulador para validar limiares, bloqueio de segurança e comandos manuais.



