# MineGuard Embedded Application

MineGuard is an ESP32 embedded application for miner safety monitoring built on
the Modest IoT Nano Framework. It reads distance, pulse, collision, SOS, and GPS
inputs through framework sensors, then updates the LCD, LEDs, buzzer, and edge
telemetry when the device state changes.

## Hardware Pins

| Peripheral | ESP32 Pin |
| --- | --- |
| GPS UART2 | RX2 = GPIO16, TX2 = GPIO17 |
| SOS button | GPIO19 |
| Pulse sensor | GPIO32 |
| Buzzer | GPIO23 |
| LCD I2C | SDA = GPIO21, SCL = GPIO22 |
| Distance sensor | TRIG = GPIO5, ECHO = GPIO18 |
| Red LED | GPIO15 |
| Green LED | GPIO2 |
| Collision sensor | GPIO4 |

## Safety Rules

- Distance alarm activates only when the measured distance is `20 cm` or less.
- High heart-rate alarm activates at `100 BPM` or more.
- Fatigue alarm activates below `55 BPM`.
- The pulse sensor clears stale readings and shows `P:---` when no valid pulse waveform is present.
- The collision sensor is interrupt-driven on `GPIO4` so short impact pulses are not missed.
- SOS is held briefly on the LCD and LEDs, but pressing the SOS button does not activate the buzzer.
- The buzzer uses a lower `450 Hz` tone for distance, pulse, and collision alarms.

## Architecture

- `MineGuardDevice` extends the framework `Device`.
- Framework sensors and MineGuard-specific sensor adapters are registered with `appendSensorToScheduler`.
- Framework actuators receive `Command` objects.
- `MineGuardTelemetryPackage` implements the framework `TelemetryPackage` contract.
- `HttpEdgeGatewayClient` dispatches queued telemetry from the framework network worker.
- `SafetyPolicy` keeps MineGuard alert rules independent from hardware code.
- The Arduino `loop()` is intentionally idle; runtime work is handled by framework tasks.

## Arduino Dependencies

Install the Modest IoT Nano Framework as an Arduino library before compiling
this sketch.

### Modest IoT Library Installation

Copy the framework folder to the Arduino libraries directory:

```plaintext
Documents\Arduino\libraries\Modest-IoT-Nano-framework-Cpp\
```

The installed library must keep this structure:

```plaintext
Modest-IoT-Nano-framework-Cpp/
├── README.md
└── src/
    ├── library.properties
    ├── ModestIoT.h
    ├── Event.h
    ├── Command.h
    ├── EventHandler.h
    ├── CommandHandler.h
    ├── Sensor.h
    ├── Sensor.cpp
    ├── Actuator.h
    ├── Actuator.cpp
    ├── Device.h
    ├── Device.cpp
    ├── Button.h
    ├── Button.cpp
    ├── Led.h
    ├── Led.cpp
    ├── UltrasonicSensor.h
    ├── UltrasonicSensor.cpp
    ├── PulseSensor.h
    ├── PulseSensor.cpp
    ├── CharacterLcdDisplay.h
    ├── CharacterLcdDisplay.cpp
    ├── WiFiConnectivityDriver.h
    ├── WiFiConnectivityDriver.cpp
    ├── HttpEdgeGatewayClient.h
    ├── HttpEdgeGatewayClient.cpp
    └── TelemetryPackage.h
```

Then include it from the sketch with:

```cpp
#include <ModestIoT.h>
```

Also install these dependencies from the Arduino Library Manager:

- TinyGPSPlus
- LiquidCrystal_I2C
- ArduinoJson

## Edge Service Connection

1. Use the Render edge service URL in `mineguard-embeddedapp.ino`:

```cpp
static const char* EDGE_TELEMETRY_URL = "https://mineguard-edgeservice.onrender.com/api/v1/telemetry";
```

2. Set the WiFi credentials for the network used by the ESP32:

```cpp
static const char* WIFI_SSID = "YOUR_WIFI_SSID";
static const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
```

3. Use the Render device credentials:

```cpp
static const char* EDGE_DEVICE_ID = "1";
static const char* EDGE_API_KEY = "fc2308f2ca52405aaad880b2c6b5a500";
```

The embedded app posts telemetry to:

```http
POST /api/v1/telemetry
X-API-Key: fc2308f2ca52405aaad880b2c6b5a500
Content-Type: application/json
```

Example payload:

```json
{
  "device_id": "1",
  "bpm": 72,
  "distance_cm": 120.0,
  "collision": false,
  "lat": -12.046374,
  "lng": -77.042793
}
```
