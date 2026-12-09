#ifndef SRC_GIMBALWEBSERVER_H
#define SRC_GIMBALWEBSERVER_H
#include "ESPAsyncWebServer.h"

class GimbalWebServer {
public:
    GimbalWebServer() = default;

    ~GimbalWebServer() = default;
    GimbalWebServer(const GimbalWebServer& other) = delete;

    void begin();

private:
    TaskHandle_t web_task_handler{};
    AsyncWebServer server{80};

    static void web_server_task(void *pvParameters);
};

#endif //SRC_GIMBALWEBSERVER_H
