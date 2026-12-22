#include "mqtt_publisher.h"

#include <Arduino.h>

#include "config/settings.h"

// shortcut: émission sur la sortie série en T-013 ; le transport Wi-Fi/MQTT
// réel, le tampon NVS et la reconnexion sont branchés en T-015/T-038.
void mqtt_publisher_publish(const TelemetryMessage& message,
                            const std::string& payload) {
  const std::string topic = std::string(MQTT_TOPIC_PREFIX) + "/" +
                            message.station_id + "/measurements";
  Serial.print(topic.c_str());
  Serial.print(' ');
  Serial.println(payload.c_str());
}
