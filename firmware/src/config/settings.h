#pragma once

#ifndef SIM_MODE
#define SIM_MODE 0
#endif

#ifndef STATION_ID
#define STATION_ID "st-meteo-01"
#endif

#ifndef SAMPLE_INTERVAL_S
#define SAMPLE_INTERVAL_S 60
#endif

#ifndef FW_VERSION
#define FW_VERSION "0.1.0-t013"
#endif

#ifndef MQTT_TOPIC_PREFIX
#define MQTT_TOPIC_PREFIX "meteo"
#endif

#ifndef ENABLE_DHT11
#define ENABLE_DHT11 1
#endif

#ifndef ENABLE_RAIN
#define ENABLE_RAIN 1
#endif

#ifndef ENABLE_LDR
#define ENABLE_LDR 1
#endif

// MQ-135 : désactivé par défaut tant que l'identité, l'alimentation, la tension
// AO et le diviseur TP3 ne sont pas vérifiés (ADR-0017).
#ifndef ENABLE_GAS
#define ENABLE_GAS 0
#endif

#ifndef GAS_IDENTITY_VERIFIED
#define GAS_IDENTITY_VERIFIED 0
#endif

// Polarité DO du module de pluie : hypothèse de travail à vérifier à l'état humide.
#ifndef RAIN_ACTIVE_LOW
#define RAIN_ACTIVE_LOW 1
#endif

// Délai minimal entre deux lectures DHT11 (la fiche impose >= 1 s).
#ifndef DHT_MIN_INTERVAL_MS
#define DHT_MIN_INTERVAL_MS 2000UL
#endif

// Taille maximale des échantillons ADC moyennés par lecture.
#define ADC_SAMPLES 8
