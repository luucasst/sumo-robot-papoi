//vista de trás

#include <Servo.h>

Servo servoEsquerdo;
Servo servoDireito;

// ---------- Pinos dos motores (TB6600) ----------
const byte PUL_E = 2;   //(PUL+)
const byte DIR_E = 3;   //(DIR+)
const byte PUL_D = 4;   //(PUL+)
const byte DIR_D = 5;   //(DIR+)

#define TRIG 6
#define ECHO 7

const int PINO_SERVO_ESQ = 8;
const int PINO_SERVO_DIR = 9;

// ---------- Parâmetros de velocidade (POR RODA) ----------
// Quanto MENOR o atraso, MAIS RÁPIDA a roda.
const long ATRASO_INICIAL_E = 400;   // roda esquerda: velocidade inicial (lento)
const long ATRASO_FINAL_E   = 100;   // roda esquerda: velocidade após a rampa (rápido)

const long ATRASO_INICIAL_D = 400;   // roda direita: velocidade inicial (lento)
const long ATRASO_FINAL_D   = 100;   // roda direita: velocidade após a rampa (rápido)

const long RAMPA = 1600;             // passos usados para acelerar (cada roda conta os seus)

const bool INVERTE_E = true;
const bool INVERTE_D = false;

// ---------- Parâmetros do sensor ----------
const float DISTANCIA_LIMITE = 90.0;              // cm: acima disso faz a ronda
const float DISTANCIA_RAMPA  = 15.0;              // cm: a esta distância ou menos usa a rampa
const unsigned long INTERVALO_LEITURA_MS = 25;    // tempo entre medições
const unsigned long TIMEOUT_ECHO_US = 11800;       // ~2 m de alcance máximo

// ---------- Estado ----------
enum Modo { INICIO, FRENTE, RONDA };
Modo modo = INICIO;
bool perto = false;

// Mede a distância em cm. Retorna -1 se nenhum eco voltou
float medirDistancia() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long duracao = pulseIn(ECHO, HIGH, TIMEOUT_ECHO_US);
  if (duracao == 0) return -1;
  return duracao * 0.034 / 2;
}

// Define o sentido de cada motor (true = frente, false = trás)
void definirDirecao(bool frenteE, bool frenteD) {
  digitalWrite(DIR_E, (frenteE != INVERTE_E) ? HIGH : LOW);
  digitalWrite(DIR_D, (frenteD != INVERTE_D) ? HIGH : LOW);
  delayMicroseconds(10);
}

// Lê o sensor e atualiza o modo. Retorna true se o modo mudou.
bool atualizarModo() {
  float d = medirDistancia();
  bool longe = (d < 0) || (d > DISTANCIA_LIMITE);
  perto = (d >= 0) && (d <= DISTANCIA_RAMPA);

  Modo novoModo = longe ? RONDA : FRENTE;
  if (novoModo == modo) return false;

  modo = novoModo;
  if (modo == RONDA) {
    definirDirecao(false, true);   // anti-horário fixo: gira sem parar enquanto estiver em ronda
    Serial.println(F("Ronda (anti-horario)"));
  } else {
    definirDirecao(true, true);
    Serial.println(F("Frente"));
  }
  return true;
}

// Calcula o atraso de UMA roda e avança o contador de rampa dela.
long calcularAtraso(long inicial, long final, long &passoRampa, bool usaRampa) {
  if (!usaRampa) {
    passoRampa = 0;               // sem rampa: velocidade inicial
    return inicial;
  }
  if (passoRampa < RAMPA) {
    long atraso = inicial - (inicial - final) * passoRampa / RAMPA;
    passoRampa++;
    return atraso;
  }
  return final;                   // rampa completa
}

void setup() {
  servoEsquerdo.attach(PINO_SERVO_ESQ);
  servoDireito.attach(PINO_SERVO_DIR);

  servoEsquerdo.write(0);
  servoDireito.write(0);
  delay(3500);
  servoEsquerdo.write(90);
  servoDireito.write(95);

  pinMode(PUL_E, OUTPUT);
  pinMode(DIR_E, OUTPUT);
  pinMode(PUL_D, OUTPUT);
  pinMode(DIR_D, OUTPUT);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  Serial.begin(9600);

  definirDirecao(true, true);

  atualizarModo();

}

void loop() {
  static unsigned long ultimaLeitura = 0;
  static long passoRampaE = 0;          // passos de rampa da roda esquerda
  static long passoRampaD = 0;          // passos de rampa da roda direita
  static unsigned long proximoE = 0;    // instante (µs) do próximo passo da esquerda
  static unsigned long proximoD = 0;    // instante (µs) do próximo passo da direita

  // Mede a distância de tempos em tempos
  if (millis() - ultimaLeitura >= INTERVALO_LEITURA_MS) {
    ultimaLeitura = millis();
    if (atualizarModo()) {
      passoRampaE = 0;
      passoRampaD = 0;
      proximoE = proximoD = micros();
    }
  }

  // Cada roda decide sozinha se já está na hora do seu próximo passo
  unsigned long agora = micros();
  bool passoE = (long)(agora - proximoE) >= 0;
  bool passoD = (long)(agora - proximoD) >= 0;

  if (passoE || passoD) {
    if (passoE) digitalWrite(PUL_E, HIGH);
    if (passoD) digitalWrite(PUL_D, HIGH);
    delayMicroseconds(5);
    digitalWrite(PUL_E, LOW);
    digitalWrite(PUL_D, LOW);

    bool usaRampa = (modo == FRENTE && perto);

    if (passoE) {
      proximoE = agora + calcularAtraso(ATRASO_INICIAL_E, ATRASO_FINAL_E, passoRampaE, usaRampa);
    }
    if (passoD) {
      proximoD = agora + calcularAtraso(ATRASO_INICIAL_D, ATRASO_FINAL_D, passoRampaD, usaRampa);
    }
  }
}
