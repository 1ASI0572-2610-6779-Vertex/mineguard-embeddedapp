#ifndef MINEGUARD_EDGE_GATEWAY_CLIENT_H
#define MINEGUARD_EDGE_GATEWAY_CLIENT_H

/**
 * @file MineGuardEdgeGatewayClient.h
 * @brief MineGuard HTTP telemetry sender built on Modest IoT transport contracts.
 */

#include <ModestIoT.h>

class MineGuardEdgeGatewayClient {
private:
    ConnectivityDriver& connectivityDriver;
    const char* telemetryEndpointUrl;
    const char* apiKey;

public:
    MineGuardEdgeGatewayClient(ConnectivityDriver& connectivityDriver,
                               const char* telemetryEndpointUrl,
                               const char* apiKey);

    bool sendTelemetryRecord(const TelemetryPackage& telemetryPackage);
};

#endif // MINEGUARD_EDGE_GATEWAY_CLIENT_H
