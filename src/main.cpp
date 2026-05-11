/**
 * ============================================================
 * PRACTICA 6 - Ejercicio 2: LECTURA DE ETIQUETA RFID (RC522)
 * ============================================================
 * Bus: SPI (Serial Peripheral Interface)
 * Placa: ESP32-S3 DevKitC-1
 * Framework: Arduino (PlatformIO)
 * Librería: MFRC522 (miguelbalboa/MFRC522)
 */

#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>

// ── Pines SPI personalizados para ESP32-S3 ──────────────────
#define PIN_MOSI  35
#define PIN_MISO  37
#define PIN_CLK   36
#define PIN_SS    10   // SDA del RC522 (Slave Select)
#define PIN_RST   9    // Reset del RC522

// ── Objeto MFRC522 y Clave ───────────────────────────────────
MFRC522 mfrc522(PIN_SS, PIN_RST);
MFRC522::MIFARE_Key key; // NUEVO: Clave para acceder a la memoria

// ── Prototipos ───────────────────────────────────────────────
void imprimirUID();
void imprimirTipoTarjeta();
void leerMensajePersonalizado(); // NUEVA FUNCIÓN

// ────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(9600); // Recuerda usar 9600 en tu monitor serie
    while (!Serial) { delay(10); }

    Serial.println("\n=== Practica 6 - Ejercicio 2: Lector RFID RC522 ===\n");

    // Inicializar SPI con pines personalizados ESP32-S3
    SPI.begin(PIN_CLK, PIN_MISO, PIN_MOSI, PIN_SS);

    // Inicializar el módulo RC522
    mfrc522.PCD_Init();
    delay(4);  // Pequeño delay de estabilización

    // Mostrar versión del firmware del RC522
    Serial.print("Version firmware RC522: 0x");
    byte v = mfrc522.PCD_ReadRegister(MFRC522::VersionReg);
    Serial.println(v, HEX);

    if (v == 0x00 || v == 0xFF) {
        Serial.println("ADVERTENCIA: No se detecta el RC522. Comprueba el cableado.");
    }

    // NUEVO: Inicializar la clave de seguridad por defecto (FFFFFFFFFFFF)
    for (byte i = 0; i < 6; i++) {
        key.keyByte[i] = 0xFF;
    }

    Serial.println("Lectura del UID y del Mensaje");
    Serial.println("Acerca una tarjeta o llavero RFID al lector...\n");
}

// ────────────────────────────────────────────────────────────
void loop() {
    // ── Esperar nueva tarjeta ─────────────────────────────────
    if (!mfrc522.PICC_IsNewCardPresent()) {
        delay(50);
        return;
    }

    // ── Leer el número de serie (UID) ─────────────────────────
    if (!mfrc522.PICC_ReadCardSerial()) {
        return;
    }

    Serial.println("Tarjeta detectada!");

    // Imprimir UID completo
    imprimirUID();

    // Imprimir tipo de tarjeta PICC
    imprimirTipoTarjeta();

    // ── NUEVO: Leer el mensaje como texto puro ────────────────
    leerMensajePersonalizado();

    // Hacer el volcado hexadecimal de todos los sectores de la tarjeta
    Serial.println("\n--- Volcado completo en HEX (Dump) ---");
    mfrc522.PICC_DumpToSerial(&(mfrc522.uid));

    Serial.println("-------------------------------\n");

    // ── Detener comunicación con la tarjeta actual ─────────────
    mfrc522.PICC_HaltA();       // Comando HALT → tarjeta pasa a estado HALT
    mfrc522.PCD_StopCrypto1();  // Detener cifrado (por si se usó autenticación)

    delay(1000); // Pausa para evitar múltiples lecturas de la misma tarjeta
}

// ────────────────────────────────────────────────────────────
void imprimirUID() {
    Serial.print("Card UID:");
    for (byte i = 0; i < mfrc522.uid.size; i++) {
        Serial.print(mfrc522.uid.uidByte[i] < 0x10 ? " 0" : " ");
        Serial.print(mfrc522.uid.uidByte[i], HEX);
    }
    Serial.println();
    Serial.printf("Longitud UID: %d bytes\n", mfrc522.uid.size);
}

// ────────────────────────────────────────────────────────────
void imprimirTipoTarjeta() {
    MFRC522::PICC_Type piccType = mfrc522.PICC_GetType(mfrc522.uid.sak);
    Serial.print("Tipo PICC: ");
    Serial.println(mfrc522.PICC_GetTypeName(piccType));
}

// ────────────────────────────────────────────────────────────
/**
 * NUEVA FUNCIÓN: Extrae los 16 bytes del Bloque 4 y los muestra como texto
 */
void leerMensajePersonalizado() {
    byte block = 4; // Bloque donde guardaste el texto antes
    byte buffer[18];
    byte size = sizeof(buffer);
    MFRC522::StatusCode status;

    Serial.print("Autenticando para leer bloque de memoria... ");

    // Nos autenticamos para poder leer la tarjeta
    status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, block, &key, &(mfrc522.uid));
    if (status != MFRC522::STATUS_OK) {
        Serial.println("Fallo!");
        return;
    }
    Serial.println("OK");

    // Leemos la memoria
    status = mfrc522.MIFARE_Read(block, buffer, &size);
    if (status != MFRC522::STATUS_OK) {
        Serial.print("Error al leer el bloque: ");
        Serial.println(mfrc522.GetStatusCodeName(status));
    } else {
        Serial.print(">>> TU MENSAJE ES: '");
        
        // Imprimimos el contenido interpretándolo como caracteres
        for (byte i = 0; i < 16; i++) {
            // Rango de caracteres legibles (ASCII de 32 a 126)
            if (buffer[i] >= 32 && buffer[i] <= 126) {
                Serial.write(buffer[i]);
            } else {
                // Si hay bytes vacíos o ruido, no imprimimos caracteres raros
                Serial.print(" "); 
            }
        }
        Serial.println("' <<<");
    }
}