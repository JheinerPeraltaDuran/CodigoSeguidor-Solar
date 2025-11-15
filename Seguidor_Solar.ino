// Seguidor solar con 4 sensores de temperatura (LM35) + 2 servos + LEDs
// Los servos se mueven hacia el sensor más caliente

#include <ESP32Servo.h>

// Pines sensores temperatura (ADC1)
const int PIN_SENSOR_TEMPERATURA_SUPERIOR_IZQUIERDO = 34;
const int PIN_SENSOR_TEMPERATURA_SUPERIOR_DERECHO = 35;
const int PIN_SENSOR_TEMPERATURA_INFERIOR_IZQUIERDO = 32;
const int PIN_SENSOR_TEMPERATURA_INFERIOR_DERECHO = 33;

// Pines servos
const int PIN_SERVO_PANORAMICO_HORIZONTAL = 18;
const int PIN_SERVO_INCLINACION_VERTICAL = 19;

// Pines LEDs
const int PIN_LED_1 = 25;
const int PIN_LED_2 = 26;
const int PIN_LED_3 = 27;
const int PIN_LED_4 = 14;

// Posición inicial servos
int anguloServoHorizontal = 90;
int anguloServoVertical = 90;

// Parámetros de control AJUSTADOS
const float GANANCIA_PROPORCIONAL_MOVIMIENTO = 30.0;
const int ZONA_MUERTA_MINIMA_DIFERENCIA = 50;
const float PASO_MAXIMO_POR_CICLO_GRADOS = 5.0;

// Control de LEDs
int ledActualEncendido = 0;
unsigned long tiempoUltimoCambioLed = 0;
const unsigned long INTERVALO_CAMBIO_LED_MILISEGUNDOS = 3000;

Servo servoMovimientoHorizontal;
Servo servoMovimientoVertical;

void setup() {
  Serial.begin(115200);

  pinMode(PIN_LED_1, OUTPUT);
  pinMode(PIN_LED_2, OUTPUT);
  pinMode(PIN_LED_3, OUTPUT);
  pinMode(PIN_LED_4, OUTPUT);

  digitalWrite(PIN_LED_1, LOW);
  digitalWrite(PIN_LED_2, LOW);
  digitalWrite(PIN_LED_3, LOW);
  digitalWrite(PIN_LED_4, LOW);

  servoMovimientoHorizontal.attach(PIN_SERVO_PANORAMICO_HORIZONTAL);
  servoMovimientoVertical.attach(PIN_SERVO_INCLINACION_VERTICAL);

  delay(100);

  servoMovimientoHorizontal.write(anguloServoHorizontal);
  servoMovimientoVertical.write(anguloServoVertical);

  Serial.println("Sistema de seguimiento solar iniciado");
  Serial.println("Posicion inicial: Horizontal=90 Vertical=90");
}

void controlarSecuenciaLeds() {
  unsigned long tiempoActual = millis();

  if (tiempoActual - tiempoUltimoCambioLed >= INTERVALO_CAMBIO_LED_MILISEGUNDOS) {
    tiempoUltimoCambioLed = tiempoActual;

    digitalWrite(PIN_LED_1, LOW);
    digitalWrite(PIN_LED_2, LOW);
    digitalWrite(PIN_LED_3, LOW);
    digitalWrite(PIN_LED_4, LOW);

    switch(ledActualEncendido) {
      case 0: digitalWrite(PIN_LED_1, HIGH); break;
      case 1: digitalWrite(PIN_LED_2, HIGH); break;
      case 2: digitalWrite(PIN_LED_3, HIGH); break;
      case 3: digitalWrite(PIN_LED_4, HIGH); break;
    }

    ledActualEncendido = (ledActualEncendido + 1) % 4;
  }
}

void loop() {
  int lecturaTemperaturaSuperiorIzquierdo = analogRead(PIN_SENSOR_TEMPERATURA_SUPERIOR_IZQUIERDO);
  int lecturaTemperaturaSuperiorDerecho = analogRead(PIN_SENSOR_TEMPERATURA_SUPERIOR_DERECHO);
  int lecturaTemperaturaInferiorIzquierdo = analogRead(PIN_SENSOR_TEMPERATURA_INFERIOR_IZQUIERDO);
  int lecturaTemperaturaInferiorDerecho = analogRead(PIN_SENSOR_TEMPERATURA_INFERIOR_DERECHO);

  int promedioTemperaturaSuperior = (lecturaTemperaturaSuperiorIzquierdo + lecturaTemperaturaSuperiorDerecho) / 2;
  int promedioTemperaturaInferior = (lecturaTemperaturaInferiorIzquierdo + lecturaTemperaturaInferiorDerecho) / 2;
  int promedioTemperaturaIzquierda = (lecturaTemperaturaSuperiorIzquierdo + lecturaTemperaturaInferiorIzquierdo) / 2;
  int promedioTemperaturaDerecha = (lecturaTemperaturaSuperiorDerecho + lecturaTemperaturaInferiorDerecho) / 2;

  int errorMovimientoHorizontal = promedioTemperaturaIzquierda - promedioTemperaturaDerecha;
  int errorMovimientoVertical = promedioTemperaturaSuperior - promedioTemperaturaInferior;

  static unsigned long ultimoDebug = 0;
  if (millis() - ultimoDebug > 1000) {
    ultimoDebug = millis();
    Serial.print("Sensores: SI="); Serial.print(lecturaTemperaturaSuperiorIzquierdo);
    Serial.print(" SD="); Serial.print(lecturaTemperaturaSuperiorDerecho);
    Serial.print(" II="); Serial.print(lecturaTemperaturaInferiorIzquierdo);
    Serial.print(" ID="); Serial.print(lecturaTemperaturaInferiorDerecho);
    Serial.print(" | ErrorH="); Serial.print(errorMovimientoHorizontal);
    Serial.print(" ErrorV="); Serial.print(errorMovimientoVertical);
    Serial.print(" | Angulos: H="); Serial.print(anguloServoHorizontal);
    Serial.print(" V="); Serial.println(anguloServoVertical);
  }

  if (abs(errorMovimientoHorizontal) < ZONA_MUERTA_MINIMA_DIFERENCIA) errorMovimientoHorizontal = 0;
  if (abs(errorMovimientoVertical) < ZONA_MUERTA_MINIMA_DIFERENCIA) errorMovimientoVertical = 0;

  float incrementoMovimientoHorizontal = (errorMovimientoHorizontal / 4095.0) * GANANCIA_PROPORCIONAL_MOVIMIENTO;
  float incrementoMovimientoVertical = (errorMovimientoVertical / 4095.0) * GANANCIA_PROPORCIONAL_MOVIMIENTO;

  incrementoMovimientoHorizontal = constrain(incrementoMovimientoHorizontal, -PASO_MAXIMO_POR_CICLO_GRADOS, PASO_MAXIMO_POR_CICLO_GRADOS);
  incrementoMovimientoVertical = constrain(incrementoMovimientoVertical, -PASO_MAXIMO_POR_CICLO_GRADOS, PASO_MAXIMO_POR_CICLO_GRADOS);

  anguloServoHorizontal = constrain(anguloServoHorizontal + (int)incrementoMovimientoHorizontal, 0, 180);
  anguloServoVertical = constrain(anguloServoVertical + (int)incrementoMovimientoVertical, 0, 180);

  servoMovimientoHorizontal.write(anguloServoHorizontal);
  servoMovimientoVertical.write(anguloServoVertical);

  controlarSecuenciaLeds();

  delay(100);
}
