#pragma once

#include <string>

#include "model.h"

void mqtt_publisher_publish(const TelemetryMessage& message,
                            const std::string& payload);
