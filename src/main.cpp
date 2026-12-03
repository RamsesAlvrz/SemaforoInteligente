
#include <Arduino.h>

// Pines de los LED
const int LED_ROJO = 25;
const int LED_AMARILLO = 26;
const int LED_VERDE = 27;

// Pines de los pulsadores
const int BTN_PEATON = 18;
const int BTN_CANCELAR = 19;

// Tiempos de la simulacion
const unsigned long TIEMPO_VERDE = 5000;
const unsigned long TIEMPO_AMARILLO = 3000;
const unsigned long TIEMPO_ROJO = 10000;
const unsigned long ANTIRREBOTE = 50;

// Estados del semaforo
enum Estado {
    VERDE,
    AMARILLO,
    ROJO
};

Estado estadoActual = VERDE;

bool solicitudPeatonal = false;
unsigned long inicioEstado = 0;

// Control antirrebote de pulsadores
struct Pulsador {
    int pin;
    bool lecturaAnterior;
    bool estadoEstable;
    unsigned long ultimoCambio;
};

Pulsador peaton = {BTN_PEATON, HIGH, HIGH, 0};
Pulsador cancelar = {BTN_CANCELAR, HIGH, HIGH, 0};

// Detectar una pulsacion valida
bool detectarPulsacion(Pulsador &boton) {
    bool lectura = digitalRead(boton.pin);
    unsigned long ahora = millis();

    if (lectura != boton.lecturaAnterior) {
        boton.ultimoCambio = ahora;
        boton.lecturaAnterior = lectura;
    }

    if (ahora - boton.ultimoCambio >= ANTIRREBOTE) {
        if (lectura != boton.estadoEstable) {
            boton.estadoEstable = lectura;

            if (boton.estadoEstable == LOW) {
                return true;
            }
        }
    }

    return false;
}

// Cambiar el estado del semaforo
void cambiarEstado(Estado nuevoEstado) {
    estadoActual = nuevoEstado;
    inicioEstado = millis();

    digitalWrite(LED_ROJO, LOW);
    digitalWrite(LED_AMARILLO, LOW);
    digitalWrite(LED_VERDE, LOW);

    switch (estadoActual) {
        case VERDE:
            digitalWrite(LED_VERDE, HIGH);
            Serial.println("[VERDE] Paso vehicular habilitado.");
            break;

        case AMARILLO:
            digitalWrite(LED_AMARILLO, HIGH);
            Serial.println("[AMARILLO] Transicion de seguridad.");
            break;

        case ROJO:
            digitalWrite(LED_ROJO, HIGH);
            Serial.println("[ROJO] Cruce peatonal simulado.");
            break;
    }
}

void setup() {
    Serial.begin(115200);

    pinMode(LED_ROJO, OUTPUT);
    pinMode(LED_AMARILLO, OUTPUT);
    pinMode(LED_VERDE, OUTPUT);

    pinMode(BTN_PEATON, INPUT_PULLUP);
    pinMode(BTN_CANCELAR, INPUT_PULLUP);

    Serial.println("==============================");
    Serial.println(" SEMAFORO INTELIGENTE - G10");
    Serial.println("==============================");

    cambiarEstado(VERDE);
}

void loop() {
    unsigned long ahora = millis();

    // Registrar solicitud peatonal
    if (detectarPulsacion(peaton)) {
        if (estadoActual == VERDE) {
            solicitudPeatonal = true;
            Serial.println("[SOLICITUD] Peaton registrado.");
        } else {
            Serial.println("[AVISO] Cruce en proceso.");
        }
    }

    // Cancelar solicitud pendiente
    if (detectarPulsacion(cancelar)) {
        if (estadoActual == VERDE && solicitudPeatonal) {
            solicitudPeatonal = false;
            Serial.println("[CANCELAR] Solicitud eliminada.");
        } else if (estadoActual != VERDE) {
            Serial.println("[SEGURIDAD] Fase no interrumpida.");
        } else {
            Serial.println("[AVISO] No hay solicitud pendiente.");
        }
    }

    // Maquina de estados
    switch (estadoActual) {
        case VERDE:
            if (solicitudPeatonal &&
                ahora - inicioEstado >= TIEMPO_VERDE) {

                solicitudPeatonal = false;
                cambiarEstado(AMARILLO);
            }
            break;

        case AMARILLO:
            if (ahora - inicioEstado >= TIEMPO_AMARILLO) {
                cambiarEstado(ROJO);
            }
            break;

        case ROJO:
            if (ahora - inicioEstado >= TIEMPO_ROJO) {
                cambiarEstado(VERDE);
            }
            break;
    }
}
