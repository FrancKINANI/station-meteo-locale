
#include <Arduino.h>
#include <DHT.h>

// =====================================================
// 1. CONFIGURATION DES BROCHES
// =====================================================

#define DHT_PIN       4
#define DHT_TYPE      DHT11

#define MQ135_PIN     34
#define RAIN_PIN      27
#define LDR_PIN       32

// =====================================================
// 2. CONFIGURATION
// =====================================================

const unsigned long MEASUREMENT_INTERVAL = 3000;

// Sur beaucoup de modules de pluie, DO = LOW signifie
// qu'une détection est active.
// À vérifier sur ton module réel.
const bool RAIN_ACTIVE_LOW = true;

// Nombre de lectures ADC pour réduire le bruit
const int ADC_SAMPLES = 10;

// =====================================================
// 3. OBJETS ET VARIABLES
// =====================================================

DHT dht(DHT_PIN, DHT_TYPE);

unsigned long lastMeasurement = 0;

// =====================================================
// 4. LECTURE ANALOGIQUE MOYENNE
// =====================================================

int readAverageADC(int pin) {
    long total = 0;

    for (int i = 0; i < ADC_SAMPLES; i++) {
        total += analogRead(pin);
        delay(5);
    }

    return total / ADC_SAMPLES;
}

// =====================================================
// 5. TEST DU DHT11
// =====================================================

void testDHT11() {
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    Serial.println("\n--- DHT11 ---");

    if (isnan(temperature) || isnan(humidity)) {
        Serial.println("ERREUR : lecture DHT11 impossible");
        return;
    }

    Serial.print("Temperature : ");
    Serial.print(temperature);
    Serial.println(" °C");

    Serial.print("Humidite : ");
    Serial.print(humidity);
    Serial.println(" %");
}

// =====================================================
// 6. TEST DU MQ-135
// =====================================================

void testMQ135() {
    int rawValue = readAverageADC(MQ135_PIN);

    uint32_t voltage_mV = analogReadMilliVolts(MQ135_PIN);

    Serial.println("\n--- MQ-135 ---");

    Serial.print("Valeur ADC brute : ");
    Serial.println(rawValue);

    Serial.print("Tension au GPIO34 : ");
    Serial.print(voltage_mV);
    Serial.println(" mV");

    Serial.println(
        "Note : valeur brute indicative, pas une concentration de gaz."
    );
}

// =====================================================
// 7. TEST DU CAPTEUR DE PLUIE
// =====================================================

void testRainSensor() {
    int digitalValue = digitalRead(RAIN_PIN);

    bool rainDetected;

    if (RAIN_ACTIVE_LOW) {
        rainDetected = (digitalValue == LOW);
    } else {
        rainDetected = (digitalValue == HIGH);
    }

    Serial.println("\n--- CAPTEUR DE PLUIE ---");

    Serial.print("Sortie DO : ");
    Serial.println(digitalValue);

    Serial.print("Detection : ");

    if (rainDetected) {
        Serial.println("EAU DETECTEE");
    } else {
        Serial.println("PAS DE DETECTION");
    }
}

// =====================================================
// 8. TEST DU LDR
// =====================================================

void testLDR() {
    int rawValue = readAverageADC(LDR_PIN);

    uint32_t voltage_mV = analogReadMilliVolts(LDR_PIN);

    Serial.println("\n--- LDR ---");

    Serial.print("Valeur ADC brute : ");
    Serial.println(rawValue);

    Serial.print("Tension au GPIO32 : ");
    Serial.print(voltage_mV);
    Serial.println(" mV");

    Serial.println(
        "Note : valeur indicative, pas encore calibree en lux."
    );
}

// =====================================================
// 9. INITIALISATION
// =====================================================

void setup() {
    Serial.begin(115200);

    delay(1000);

    Serial.println("\n================================");
    Serial.println("   STATION METEO - SENSOR TEST");
    Serial.println("================================");

    // Configuration des entrées
    pinMode(MQ135_PIN, INPUT);
    pinMode(RAIN_PIN, INPUT);
    pinMode(LDR_PIN, INPUT);

    // Résolution ADC : 12 bits (0 à 4095)
    analogReadResolution(12);

    // Plage de mesure ADC adaptée aux entrées ESP32
    analogSetPinAttenuation(MQ135_PIN, ADC_11db);
    analogSetPinAttenuation(LDR_PIN, ADC_11db);

    // Initialisation du DHT11
    dht.begin();

    Serial.println("Initialisation terminee.");
    Serial.println("Moniteur serie : 115200 bauds");

    Serial.println("\nDemarrage des mesures...");
}

// =====================================================
// 10. BOUCLE PRINCIPALE
// =====================================================

void loop() {

    unsigned long currentTime = millis();

    if (currentTime - lastMeasurement >= MEASUREMENT_INTERVAL) {

        lastMeasurement = currentTime;

        Serial.println("\n\n################################");
        Serial.println("       NOUVEAU CYCLE");
        Serial.println("################################");

        testDHT11();

        testMQ135();

        testRainSensor();

        testLDR();

        Serial.println("\n===== FIN DU CYCLE =====");
    }
}
