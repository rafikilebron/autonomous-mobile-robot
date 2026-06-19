#include "BluetoothSerial.h" //Libreria para controlar el modulo BT integrado en ESP32
#include <TinyGPS++.h>  // Librería para GPS NEO-6M
#include <HardwareSerial.h>
#include <analogWrite.h>
#include "driver/adc.h" // Librería para configurar y manejar ADC
#include <ESP32Servo.h> //Libreria para manejar los servos en ESP32
#include <esp_task_wdt.h> // Librería para Watchdog Timer

// Configuración del WDT
#define WDT_TIMEOUT 10  // Tiempo máximo para alimentar el WDT (en segundos)

//Pines Puente H
#define PWMA 0
#define AIN2 4
#define AIN1 16
#define STBY 17
#define BIN1 5
#define BIN2 18
#define PWMB 19
int speed = 180;

//-----SERVO-------
Servo servoMotor; //objeto de la clase SERVO
const int servoPin = 13; //GPIO 13
int inicial = 90;
int right = 45;
int left = 135;

// --- Configuración Bluetooth ---
BluetoothSerial SerialBT;
String device_name = "ESP32-BT-Slave";

// --- Pines del HC-SR04 ---
const int TRIG_PIN = 15; //GPIO15
const int ECHO_PIN = 2; //GPIO 2
const int distanciaUmbral = 30; //Limite de distancia en CM

// --- Configuración del GPS ---
#define RXD2 3  // RX del GPS GPIO3
#define TXD2 11  // TX del GPS GPIO11
TinyGPSPlus gps;  // Configuración del puerto UART para el GPS
HardwareSerial gpsSerial(0); // UART0 en ESP32

// Variables para distancia
long duration;
float distance;

// Flags para modo automático & ADC
bool modoAutomatico = false;
bool ADC = false;

void setup() {
  Serial.begin(9600);
  SerialBT.begin(device_name);  //Nombre del ESP32 en BT
  Serial.printf("The device with name \"%s\" is started.\nNow you can pair it with Bluetooth!\n", device_name.c_str());
  gpsSerial.begin(9600, SERIAL_8N1, 3, 1); // Velocidad 9600, RX = GPIO3, TX = GPI1
  //---------ULTRASONICO---------
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  //-----------PUENTE H------------
  pinMode(PWMA, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(STBY, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  pinMode(PWMB, OUTPUT);
  digitalWrite(STBY, LOW);
  //------------ADC----------------
  adc1_config_width(ADC_WIDTH_BIT_12); // Configurar ADC a resolución de 12 bits
  // Configurar los 6 canales de ADC con una atenuación de 11 dB (3.3V -> Vref)
  adc1_config_channel_atten(ADC1_CHANNEL_0, ADC_ATTEN_DB_11); // GPIO36
  adc1_config_channel_atten(ADC1_CHANNEL_3, ADC_ATTEN_DB_11); // GPIO39
  adc1_config_channel_atten(ADC1_CHANNEL_6, ADC_ATTEN_DB_11); // GPIO34
  adc1_config_channel_atten(ADC1_CHANNEL_7, ADC_ATTEN_DB_11); // GPIO35
  adc1_config_channel_atten(ADC1_CHANNEL_4, ADC_ATTEN_DB_11); // GPIO32
  adc1_config_channel_atten(ADC1_CHANNEL_5, ADC_ATTEN_DB_11); // GPIO33
  Serial.println(F("Configuración completada. Leyendo 6 canales de ADC1..."));
  Serial.println(F("CH0\tCH1\tCH2\tCH3\tCH4\tCH5"));
  // Inicializar el servo
  servoMotor.attach(servoPin);
  servoMotor.write(inicial);  // Posición inicial al frente

  // Inicializar Watchdog Timer
  if (esp_task_wdt_init(WDT_TIMEOUT, true) == ESP_OK) {
    SerialBT.println("WDT inicializado correctamente.");
    Serial.println("WDT inicializado correctamente.");
  } else {
    SerialBT.println("Error al inicializar el WDT.");
    Serial.println("Error al inicializar el WDT.");
  }
  if (esp_task_wdt_add(NULL) == ESP_OK) {
    SerialBT.println("Tarea principal registrada en el WDT.");
    Serial.println("Tarea principal registrada en el WDT.");
  } else {
    SerialBT.println("Error al registrar la tarea principal.");
    Serial.println("Error al registrar la tarea principal.");
  }
}

void loop() {
  // Alimentar el Watchdog Timer
  if (esp_task_wdt_reset() != ESP_OK) {
    Serial.println("Error al resetear el WDT.");
  }

  if (SerialBT.available()) {
    char command = SerialBT.read();
    // --- Lectura de comandos Bluetooth ---
    switch (command) {
      case 'A': // Avanza
        adelante();
        modoAutomatico = false;
        ADC = false;
        enviarMensajeBT("Motores avanzando.");
        break;

      case 'B': // Retrocede
        atras();
        modoAutomatico = false;
        ADC = false;
        enviarMensajeBT("Motores retrocediendo.");
        break;

      case 'I': // Gira izquierda
        izquierda();
        modoAutomatico = false;
        ADC = false;
        enviarMensajeBT("Girando a la izquierda.");
        break;

      case 'D': // Gira derecha
        derecha();
        modoAutomatico = false;
        ADC = false;
        enviarMensajeBT("Girando a la derecha.");
        break;

      case 'S': // Detiene motores
        stop();
        modoAutomatico = false;
        ADC = false;
        enviarMensajeBT("Motores detenidos.");
        break;

      case 'T': // Activa modo automático
        modoAutomatico = true;
        ADC = false;
        enviarMensajeBT("Modo automático activado.");
        break;

      case 'H':
          modoAutomatico = false;
          ADC=false;
          speed=200;
          break;

      case 'M':
        modoAutomatico = false;
        ADC=false;
        speed=180;
        break;

      case 'L':
        modoAutomatico = false;
        ADC=false;
        speed=150;
        break;

      case 'G':
        modoAutomatico = false;
        ADC = false;
        mostrarDatosGPS();
        break;

      case 'F':
        modoAutomatico = false;
        ADC = true;
        break;

      case '?':
        modoAutomatico = false;
        ADC=false;
        SerialBT.println(F(" ----- Opciones -----"));
        SerialBT.println(F("A -> AVANZAR"));
        SerialBT.println(F("B -> ATRAS"));
        SerialBT.println(F("I -> IZQUIERDA"));
        SerialBT.println(F("D -> DERECHA"));
        SerialBT.println(F("S -> STOP"));
        SerialBT.println(F("T -> MODO AUTOMATICO"));
        SerialBT.println(F("H/L/M -> VELOCIDADES"));
        SerialBT.println(F("G -> GPS"));
        SerialBT.println(F("F-> SEGUIDOR LINEA NEGRA"));
        break;

      default:
        enviarMensajeBT("Comando desconocido.");
        break;
    }
  }

  // ---------Modo automático--------
  automatico();

  //----------Seguidor de línea------
  ADC_lecture();
}


// ---------Función para motores-----------
void adelante() {
  digitalWrite(STBY, HIGH);
  digitalWrite(AIN1, HIGH);
  digitalWrite(AIN2, LOW);
  digitalWrite(BIN1, LOW);
  digitalWrite(BIN2, HIGH);
  analogWrite(PWMA, speed);
  analogWrite(PWMB, speed);
}

void izquierda() {
  digitalWrite(STBY, HIGH);
  digitalWrite(AIN1, HIGH);
  digitalWrite(AIN2, LOW);
  digitalWrite(BIN1, HIGH);
  digitalWrite(BIN2, LOW);
  analogWrite(PWMA, speed);
  analogWrite(PWMB, speed);
}

void derecha() {
  digitalWrite(STBY, HIGH);
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, HIGH);
  digitalWrite(BIN1, LOW);
  digitalWrite(BIN2, HIGH);
  analogWrite(PWMA, speed);
  analogWrite(PWMB, speed);
}

void atras() {
  digitalWrite(STBY, HIGH);
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, HIGH);
  digitalWrite(BIN1, HIGH);
  digitalWrite(BIN2, LOW);
  analogWrite(PWMA, speed);
  analogWrite(PWMB, speed);
}

void stop() {
  digitalWrite(STBY, LOW);
}

// --------------HC-SR04------------
float medirDistancia() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH);
  return (duration * 0.0343) / 2;  // Conversión a cm
}

// --- Función para mostrar datos del GPS ---
void mostrarDatosGPS() {
  while (gpsSerial.available() > 0) {
    char c = gpsSerial.read();
    if (gps.encode(c)) { // Procesar datos con TinyGPS++
      if (gps.location.isUpdated()) { // Si hay datos de ubicación nuevos
        SerialBT.print(F("Latitud: "));
        SerialBT.println(gps.location.lat(), 6); // 6 decimales de precisión
        SerialBT.print(F("Longitud: "));
        SerialBT.println(gps.location.lng(), 6);
        SerialBT.print(F("Altitud: "));
        SerialBT.println(gps.altitude.meters());
        SerialBT.print(F("Satélites: "));
        SerialBT.println(gps.satellites.value());
        SerialBT.print(F("Precisión HDOP: "));
        SerialBT.println(gps.hdop.value());
        SerialBT.println("----------------------------------");
        //FECHA
        SerialBT.print(F("Fecha: "));
        SerialBT.print(gps.date.day());
        SerialBT.print("/");
        SerialBT.print(gps.date.month());
        SerialBT.print("/");
        SerialBT.println(gps.date.year());
        //HORA
        SerialBT.print(F("Hora: "));
        SerialBT.print(gps.time.hour());
        SerialBT.print(":");
        SerialBT.print(gps.time.minute());
        SerialBT.print(":");
        SerialBT.println(gps.time.second());
      }
    }
  }
  // Mensaje si no hay datos
  if (gps.charsProcessed() < 10) {
    SerialBT.println(F("Esperando señal GPS..."));
  }
}

void ADC_lecture(){
  if(ADC){
    int analogValues[6];
    speed=120;
    // Leer valores de los 6 canales del ADC
    analogValues[0] = adc1_get_raw(ADC1_CHANNEL_0); // GPIO36
    analogValues[1] = adc1_get_raw(ADC1_CHANNEL_3); // GPIO39
    analogValues[2] = adc1_get_raw(ADC1_CHANNEL_6); // GPIO34
    analogValues[3] = adc1_get_raw(ADC1_CHANNEL_7); // GPIO35
    analogValues[4] = adc1_get_raw(ADC1_CHANNEL_4); // GPIO32
    analogValues[5] = adc1_get_raw(ADC1_CHANNEL_5); // GPIO33
    // Mostrar valores en formato de tabla (6 columnas)
    for (int i = 0; i < 6; i++) {
      Serial.print(analogValues[i]);
      if (i < 5) Serial.print("\t"); // Tabulador entre columnas
    }
    Serial.println(); // Nueva línea después de imprimir todos los canales
    delay(10); // Pausa de 100 ms antes de la próxima lectura

    if(analogValues[0] > 4000 && analogValues[1] > 4000){
      izquierda();
    }
    else if(analogValues[2] > 4000 && analogValues[3] > 4000){
      adelante();
    }
    else if(analogValues[4] > 4000 && analogValues[5] > 4000){
      derecha();
    }
    else if(analogValues[0] < 4000 &&
            analogValues[1] < 4000 &&
            analogValues[2] < 4000 &&
            analogValues[3] < 4000 &&
            analogValues[4] < 4000 &&
            analogValues[5] < 4000){
      atras();
    }
  }
}

void automatico(){
  if (modoAutomatico) {
    adelanteServo();
    servoMotor.write(inicial);
    float distancia = medirDistancia();
    SerialBT.print(F("Distancia: "));
    SerialBT.println(distancia);
    //Tomar decision
     if (distancia < distanciaUmbral) {
      stop();
      delay(500);
      // Medir distancia a la izquierda
      servoMotor.write(right);
      delay(500);
      int distanciaDer = medirDistancia();
      SerialBT.print(F("Distancia derecha: "));
      SerialBT.println(distanciaDer);
      // Medir distancia a la derecha
      servoMotor.write(left);
      delay(500);
      int distanciaIzq = medirDistancia();
      SerialBT.print(F("Distancia izquierda: "));
      SerialBT.println(distanciaIzq);
      // Volver a posición inicial del servo
      servoMotor.write(inicial);
      delay(500);
      // Determinar dirección más segura
      if (distanciaIzq > distanciaDer) {
        atrasServo();
        delay(500);
        izquierdaServo();
        delay(500);
      }
      else if(distanciaDer > distanciaIzq){
        atrasServo();
        delay(500);
        derechaServo();
        delay(500);
      }
      else if(distanciaIzq < distanciaUmbral && distanciaDer < distanciaUmbral){
      atrasServo();
      delay(500);
      derechaServo();
      delay(1000);
      }
    }
    else if(distancia >= distanciaUmbral){
      adelanteServo();
    }
  }
}

// --- Función para enviar mensajes por Bluetooth y Monitor Serial ---
void enviarMensajeBT(const char* mensaje) {
  SerialBT.println(mensaje);
  Serial.println(mensaje);
}

//MOTORES USANDO EL SERVOMOTOR
void adelanteServo() {
  digitalWrite(STBY, HIGH);
  digitalWrite(AIN1, HIGH);
  digitalWrite(AIN2, LOW);
  digitalWrite(BIN1, LOW);
  digitalWrite(BIN2, HIGH);
  digitalWrite(PWMA, HIGH);
  digitalWrite(PWMB, HIGH);
}

void izquierdaServo() {
  digitalWrite(STBY, HIGH);
  digitalWrite(AIN1, HIGH);
  digitalWrite(AIN2, LOW);
  digitalWrite(BIN1, HIGH);
  digitalWrite(BIN2, LOW);
  digitalWrite(PWMA, HIGH);
  digitalWrite(PWMB, HIGH);
}


void derechaServo() {
  digitalWrite(STBY, HIGH);
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, HIGH);
  digitalWrite(BIN1, LOW);
  digitalWrite(BIN2, HIGH);
  digitalWrite(PWMA, HIGH);
  digitalWrite(PWMB, HIGH);
}


void atrasServo() {
  digitalWrite(STBY, HIGH);
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, HIGH);
  digitalWrite(BIN1, HIGH);
  digitalWrite(BIN2, LOW);
  digitalWrite(PWMA, HIGH);
  digitalWrite(PWMB, HIGH);
}