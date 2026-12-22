#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

// ============================================================
// ROBO GRUA - ESP32 + 2 servos de rotacao continua (MG90S)
// Wokwi: deixe USAR_WOKWI = 1 (usa ESP32Servo + Monitor Serial).
// Hardware real: mude para 0 (usa PCA9685 + rede Robô_grua).
// ============================================================
#define USAR_WOKWI 1

#if USAR_WOKWI
#include <ESP32Servo.h>
Servo servoGiroSim;
Servo servoCarretelSim;
const int PIN_SERVO_GIRO_WOKWI = 18;
const int PIN_SERVO_CARRETEL_WOKWI = 19;
#endif

const char* NOME_REDE = "Robô_grua";
const char* SENHA_REDE = "18122026";
const uint16_t PORTA_HTTP = 80;

#if USAR_WOKWI
const char* WIFI_WOKWI = "Wokwi-GUEST";
const char* SENHA_WOKWI = "";
#endif

// Canais utilizados no PCA9685 (hardware real)
const uint8_t CANAL_SERVO_GIRO = 0;
const uint8_t CANAL_SERVO_CARRETEL = 1;

// Comunicacao I2C do ESP32 com o PCA9685
const int PIN_SDA_PCA = 21;
const int PIN_SCL_PCA = 22;

Adafruit_PWMServoDriver pca = Adafruit_PWMServoDriver(0x40);

const int PIN_LED = 25;
const int PIN_BUZZER = 26;

const int PARADO_GIRO = 90;
const int PARADO_CARRETEL = 90;
const int VELOCIDADE_WEB = 45;
const unsigned long TEMPO_WEB_MS = 700;

WebServer server(PORTA_HTTP);

int comandoGiro = PARADO_GIRO;
int comandoCarretel = PARADO_CARRETEL;
bool webGiroAtivo = false;
bool webCarretelAtivo = false;
int webGiroComando = PARADO_GIRO;
int webCarretelComando = PARADO_CARRETEL;
unsigned long ultimoComandoGiroWeb = 0;
unsigned long ultimoComandoCarretelWeb = 0;

bool giroSolto = false;
bool carretelSolto = false;

// Pagina de controle (HTML)
const char PAGINA[] PROGMEM = R"HTML(
<!doctype html><html lang="pt-br"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Controle da Robô Grua</title>
<style>
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{height:100%}
body{margin:0;font-family:"Trebuchet MS",Verdana,sans-serif;background:#d9dde0;color:#20262c;
 display:flex;align-items:center;justify-content:center;padding:16px;
 -webkit-user-select:none;user-select:none;touch-action:none}
main{width:100%;max-width:380px}
h1{margin:0 0 4px;text-align:center;font-size:26px;letter-spacing:.5px}
.conexao{display:flex;align-items:center;justify-content:center;gap:8px;margin:0 0 16px;font-size:14px;color:#4b5560}
.luz{width:10px;height:10px;border-radius:50%;background:#b42318}
.luz.ok{background:#2e9e4f}
.controle{background:#2b3138;border-radius:28px;padding:22px;box-shadow:0 10px 0 #14181c,0 18px 28px #0004}
.cruz{display:grid;grid-template-columns:repeat(3,1fr);grid-template-rows:repeat(3,1fr);gap:8px;aspect-ratio:1/1}
.cruz button{border:0;border-radius:16px;background:#f2b705;color:#20262c;
 display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;
 font-family:inherit;font-size:13px;font-weight:bold;box-shadow:0 6px 0 #a67c00;
 transition:transform .05s,box-shadow .05s,background .05s;touch-action:none}
.cruz button .seta{font-size:40px;line-height:1}
.cruz button.on{transform:translateY(5px);box-shadow:0 1px 0 #a67c00;background:#ffd23f}
.cruz button:focus-visible{outline:3px solid #fff;outline-offset:2px}
.cima{grid-column:2;grid-row:1}.esq{grid-column:1;grid-row:2}.dir{grid-column:3;grid-row:2}.baixo{grid-column:2;grid-row:3}
.centro{grid-column:2;grid-row:2;border-radius:50%;background:#3a424a;margin:14px;box-shadow:inset 0 3px 8px #0008}
.dica{margin:18px 0 0;text-align:center;font-size:14px;color:#4b5560}
</style></head><body><main>
<h1>Robô grua</h1>
<p class="conexao"><span class="luz" id="luz"></span><span id="txt">Conectando...</span></p>
<section class="controle"><div class="cruz">
<button class="cima" data-axis="carretel" data-dir="up" data-key="ArrowUp"><span class="seta">↑</span>Subir</button>
<button class="esq" data-axis="giro" data-dir="left" data-key="ArrowLeft"><span class="seta">←</span>Esquerda</button>
<div class="centro"></div>
<button class="dir" data-axis="giro" data-dir="right" data-key="ArrowRight"><span class="seta">→</span>Direita</button>
<button class="baixo" data-axis="carretel" data-dir="down" data-key="ArrowDown"><span class="seta">↓</span>Descer</button>
</div></section>
<p class="dica">Segure para mover. Solte para parar.</p>
</main><script>
const estado={giro:null,carretel:null},timers={};
function enviar(eixo,dir){fetch('/cmd?eixo='+eixo+'&dir='+dir,{cache:'no-store'}).catch(()=>{});}
function iniciar(b){
 const eixo=b.dataset.axis,dir=b.dataset.dir;
 if(estado[eixo]===dir)return;
 document.querySelectorAll('button[data-axis="'+eixo+'"]').forEach(x=>x.classList.remove('on'));
 estado[eixo]=dir;clearInterval(timers[eixo]);
 enviar(eixo,dir);timers[eixo]=setInterval(()=>enviar(eixo,dir),200);
 b.classList.add('on');
}
function parar(b){
 const eixo=b.dataset.axis,dir=b.dataset.dir;
 b.classList.remove('on');
 if(estado[eixo]!==dir)return;
 estado[eixo]=null;clearInterval(timers[eixo]);enviar(eixo,'stop');
}
const botoes=[...document.querySelectorAll('button[data-axis]')];
botoes.forEach(b=>{
 b.addEventListener('pointerdown',e=>{e.preventDefault();try{b.setPointerCapture(e.pointerId);}catch(x){}iniciar(b);});
 ['pointerup','pointercancel','lostpointercapture'].forEach(t=>b.addEventListener(t,()=>parar(b)));
 b.addEventListener('contextmenu',e=>e.preventDefault());
});
addEventListener('keydown',e=>{const b=botoes.find(x=>x.dataset.key===e.key);if(b){e.preventDefault();iniciar(b);}});
addEventListener('keyup',e=>{const b=botoes.find(x=>x.dataset.key===e.key);if(b){e.preventDefault();parar(b);}});
function soltarTudo(){botoes.forEach(parar);}
addEventListener('blur',soltarTudo);
document.addEventListener('visibilitychange',()=>{if(document.hidden)soltarTudo();});
async function verificar(){
 const luz=document.getElementById('luz'),txt=document.getElementById('txt');
 try{const r=await fetch('/status',{cache:'no-store'});if(!r.ok)throw 0;luz.className='luz ok';txt.textContent='Conectado à grua';}
 catch(e){luz.className='luz';txt.textContent='Sem conexão com a grua';}
}
setInterval(verificar,2000);verificar();
</script></body></html>
)HTML";

void escreverServoPCA(uint8_t canal, int angulo) {
  angulo = constrain(angulo, 0, 180);
#if USAR_WOKWI
  if (canal == CANAL_SERVO_GIRO) {
    if (!servoGiroSim.attached()) servoGiroSim.attach(PIN_SERVO_GIRO_WOKWI, 500, 2500);
    servoGiroSim.write(angulo);
  } else if (canal == CANAL_SERVO_CARRETEL) {
    if (!servoCarretelSim.attached()) servoCarretelSim.attach(PIN_SERVO_CARRETEL_WOKWI, 500, 2500);
    servoCarretelSim.write(angulo);
  }
#else
  const int pulsoMinimoUs = 500;
  const int pulsoMaximoUs = 2500;
  const float frequenciaPWM = 50.0;

  int pulsoUs = map(angulo, 0, 180, pulsoMinimoUs, pulsoMaximoUs);
  int contagem = (int)(pulsoUs * 4096.0 * frequenciaPWM / 1000000.0);
  contagem = constrain(contagem, 0, 4095);

  pca.setPWM(canal, 0, contagem);
#endif
}

void liberarServoPCA(uint8_t canal) {
#if USAR_WOKWI
  if (canal == CANAL_SERVO_GIRO && servoGiroSim.attached()) {
    servoGiroSim.write(PARADO_GIRO);
  } else if (canal == CANAL_SERVO_CARRETEL && servoCarretelSim.attached()) {
    servoCarretelSim.write(PARADO_CARRETEL);
  }
#else
  pca.setPWM(canal, 0, 4096);
#endif
}

void pararGiro() {
  webGiroAtivo = false;
  webGiroComando = PARADO_GIRO;
  comandoGiro = PARADO_GIRO;
  liberarServoPCA(CANAL_SERVO_GIRO);
  giroSolto = true;
}

void pararCarretel() {
  webCarretelAtivo = false;
  webCarretelComando = PARADO_CARRETEL;
  comandoCarretel = PARADO_CARRETEL;
  liberarServoPCA(CANAL_SERVO_CARRETEL);
  carretelSolto = true;
}

void pararTudo() { pararGiro(); pararCarretel(); }

// Aplica a mesma logica do /cmd (reaproveitada pelo Serial no Wokwi)
void aplicarComando(String eixo, String dir) {
  if (eixo == "giro") {
    ultimoComandoGiroWeb = millis();
    if (dir == "left") { webGiroComando = PARADO_GIRO - VELOCIDADE_WEB; webGiroAtivo = true; }
    else if (dir == "right") { webGiroComando = PARADO_GIRO + VELOCIDADE_WEB; webGiroAtivo = true; }
    else { webGiroComando = PARADO_GIRO; webGiroAtivo = false; }
  } else if (eixo == "carretel") {
    ultimoComandoCarretelWeb = millis();
    if (dir == "down") { webCarretelComando = PARADO_CARRETEL + VELOCIDADE_WEB; webCarretelAtivo = true; }
    else if (dir == "up") { webCarretelComando = PARADO_CARRETEL - VELOCIDADE_WEB; webCarretelAtivo = true; }
    else { webCarretelComando = PARADO_CARRETEL; webCarretelAtivo = false; }
  }
}

void paginaInicial() { server.send_P(200, "text/html; charset=utf-8", PAGINA); }

void receberComando() {
  String eixo = server.arg("eixo");
  String dir = server.arg("dir");
  aplicarComando(eixo, dir);
  server.send(200, "text/plain", "OK");
}

void enviarStatus() {
  String json = "{\"wifi\":\"" + String(WiFi.getMode() == WIFI_AP ? "Access Point" : "Wokwi-GUEST") + "\"}";
  server.send(200, "application/json", json);
}

#if USAR_WOKWI
void verificarSerial() {
  if (Serial.available()) {
    char c = tolower(Serial.read());
    if (c == 'a') {
      aplicarComando("giro", "left");
      Serial.println("[SERIAL] GIRO -> ESQUERDA (angulo 45)");
    } else if (c == 'd') {
      aplicarComando("giro", "right");
      Serial.println("[SERIAL] GIRO -> DIREITA (angulo 135)");
    } else if (c == 'w') {
      aplicarComando("carretel", "up");
      Serial.println("[SERIAL] CARRETEL -> SUBIR (angulo 45)");
    } else if (c == 's') {
      aplicarComando("carretel", "down");
      Serial.println("[SERIAL] CARRETEL -> DESCER (angulo 135)");
    } else if (c == 'x') {
      pararTudo();
      Serial.println("[SERIAL] PARAR TUDO (angulo 90)");
    }
  }
}
#endif

void iniciarWiFi() {
#if USAR_WOKWI
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_WOKWI, SENHA_WOKWI, 6);
  Serial.print("Conectando ao Wi-Fi virtual Wokwi-GUEST");
  unsigned long inicio = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - inicio < 15000) {
    delay(250); Serial.print('.');
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("IP no Wokwi: http://"); Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi virtual nao conectou.");
  }
#else
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(NOME_REDE, SENHA_REDE)) {
    Serial.println("ERRO: nao foi possivel criar a rede Wi-Fi.");
    while (true) delay(1000);
  }
  Serial.println("Rede Wi-Fi criada pelo ESP32!");
  Serial.print("Nome: "); Serial.println(NOME_REDE);
  Serial.print("Senha: "); Serial.println(SENHA_REDE);
  Serial.print("IP do ESP32: http://"); Serial.println(WiFi.softAPIP());
#endif
}

void avisarRoboLigado() {
  digitalWrite(PIN_LED, HIGH);
  tone(PIN_BUZZER, 1200, 150);
  delay(220);
  tone(PIN_BUZZER, 1800, 250);
  delay(300);
  noTone(PIN_BUZZER);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_LED, LOW);

#if USAR_WOKWI
  servoGiroSim.attach(PIN_SERVO_GIRO_WOKWI, 500, 2500);
  servoCarretelSim.attach(PIN_SERVO_CARRETEL_WOKWI, 500, 2500);
  Serial.println("=== MODO SIMULACAO WOKWI ATIVO ===");
  Serial.println("Use o Monitor Serial para testar os servos:");
  Serial.println("  A = Giro ESQUERDA  |  D = Giro DIREITA");
  Serial.println("  W = Carretel SUBIR |  S = Carretel DESCER");
  Serial.println("  X = PARAR TUDO");
  Serial.println("------------------------------------------");
#else
  Wire.begin(PIN_SDA_PCA, PIN_SCL_PCA);
  if (!pca.begin()) {
    Serial.println("ERRO: PCA9685 nao encontrado. Verifique SDA, SCL e alimentacao.");
    while (true) delay(1000);
  }
  pca.setPWMFreq(50);
  delay(10);
#endif

  pararTudo();
  iniciarWiFi();

  server.on("/", HTTP_GET, paginaInicial);
  server.on("/cmd", HTTP_GET, receberComando);
  server.on("/status", HTTP_GET, enviarStatus);
  server.begin();
  Serial.print("Servidor HTTP iniciado na porta "); Serial.println(PORTA_HTTP);

  avisarRoboLigado();
}

void loop() {
  server.handleClient();
#if USAR_WOKWI
  verificarSerial();
#endif
  unsigned long agora = millis();

  if (webGiroAtivo && agora - ultimoComandoGiroWeb <= TEMPO_WEB_MS) {
    comandoGiro = webGiroComando;
    escreverServoPCA(CANAL_SERVO_GIRO, comandoGiro);
    giroSolto = false;
  } else {
    webGiroAtivo = false;
    comandoGiro = PARADO_GIRO;
    if (!giroSolto) { liberarServoPCA(CANAL_SERVO_GIRO); giroSolto = true; }
  }

  if (webCarretelAtivo && agora - ultimoComandoCarretelWeb <= TEMPO_WEB_MS) {
    comandoCarretel = webCarretelComando;
    escreverServoPCA(CANAL_SERVO_CARRETEL, comandoCarretel);
    carretelSolto = false;
  } else {
    webCarretelAtivo = false;
    comandoCarretel = PARADO_CARRETEL;
    if (!carretelSolto) { liberarServoPCA(CANAL_SERVO_CARRETEL); carretelSolto = true; }
  }

  delay(15);
}
