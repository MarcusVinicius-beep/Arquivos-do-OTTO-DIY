#include <ESP32Servo.h>

#define PIN_SERVO_GIRO 18
#define PIN_SERVO_ELEV 19
#define PIN_SERVO_ICAM 23
#define PIN_FIM_CURSO  33
#define PIN_LED        25
#define PIN_BUZZER     26
#define PIN_BATERIA    34

Servo servoGiro;
Servo servoElevacao;
Servo servoIcamento;

bool estadoAnteriorFimCurso = HIGH;

void setup() {
  Serial.begin(115200);

  servoGiro.attach(PIN_SERVO_GIRO);
  servoElevacao.attach(PIN_SERVO_ELEV);
  servoIcamento.attach(PIN_SERVO_ICAM);

  servoGiro.write(90);
  servoElevacao.write(90);
  servoIcamento.write(90); // 90 = parado para servo contínuo

  pinMode(PIN_FIM_CURSO, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  Serial.println("=== SISTEMA DA GRUA INICIADO ===");
}

void loop() {
  // Leitura do fim de curso (LOW = pressionado/ativo)
  bool fimCursoAcionado = (digitalRead(PIN_FIM_CURSO) == LOW);

  if (fimCursoAcionado) {
    digitalWrite(PIN_LED, HIGH);
    servoIcamento.write(90); // Trava o içamento por segurança
    
    // Toca o buzzer apenas na transição para evitar som contínuo travado
    if (estadoAnteriorFimCurso == HIGH) {
      tone(PIN_BUZZER, 1500, 200); // Apita por 200ms
    }
  } else {
    digitalWrite(PIN_LED, LOW);
    noTone(PIN_BUZZER);
  }
  estadoAnteriorFimCurso = fimCursoAcionado;

  // Leitura de comandos via Serial (Simulando Web Bluetooth)
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();

    if (cmd.startsWith("G")) {
      int angulo = constrain(cmd.substring(1).toInt(), 0, 180);
      servoGiro.write(angulo);
      Serial.println("Giro -> " + String(angulo) + " graus");
    } 
    else if (cmd.startsWith("E")) {
      int angulo = constrain(cmd.substring(1).toInt(), 0, 180);
      servoElevacao.write(angulo);
      Serial.println("Elevacao -> " + String(angulo) + " graus");
    } 
    else if (cmd.startsWith("I")) {
      int vel = constrain(cmd.substring(1).toInt(), 0, 180);
      if (fimCursoAcionado && vel > 90) {
        Serial.println("BLOQUEADO: Fim de curso ativo! Nao pode subir.");
      } else {
        servoIcamento.write(vel);
        Serial.println("Icamento velocidade -> " + String(vel));
      }
    }
    else if (cmd == "B") {
      int leituraADC = analogRead(PIN_BATERIA);
      float tensaoPino = (leituraADC / 4095.0) * 3.3;
      float tensaoBateria = tensaoPino * ((100.0 + 47.0) / 47.0);
      Serial.println("Tensao estimada da bateria 2S: " + String(tensaoBateria, 2) + " V");
    }
  }
}