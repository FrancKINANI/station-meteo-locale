#pragma once

// Affectation de travail (ADR-0017) — à confirmer électriquement avant usage réel.
#define DHT_PIN 4
#define MQ135_PIN 34
#define RAIN_PIN 27
#define LDR_PIN 32

// Conflit documenté TP3 (GPIO26) vs exemple firmware (GPIO2) : la LED reste
// volontairement sans GPIO sélectionné tant que la vérification physique n'a
// pas tranché (ADR-0017).
#define LED_PIN_TP3 26
#define LED_PIN_FIRMWARE_EXAMPLE 2
