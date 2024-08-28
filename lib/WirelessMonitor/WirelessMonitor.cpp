// Headers
#include "WirelessMonitor.h"
#include <Bluepad32.h>
#include "EmbeddedFiles.h"

// Constants
// The address serial monitor is available at http://serialmonitor.local -- can be changed in 'embeddedfiles.cpp'
const char* ssid = "ESP32-AP";
const char* password = "12345678";
const byte DNS_PORT = 53;
const int ws_port = 81;
const int server_port = 80;
const int serial_port = 9600;

// WirelessMonitor Class Implementation
// WirelessMonitor::WirelessMonitor() : server(server_port), webSocket(ws_port), logBuffer("") {}
WirelessMonitor::WirelessMonitor() : server(server_port), webSocket(ws_port) {}

void WirelessMonitor::print(const String& message) {
    Console.println(message);
    // logBuffer += message + "<br>";
    webSocket.broadcastTXT(message.c_str());
}

void WirelessMonitor::setup() {
    // Console.begin(serial_port);
    initWiFi();
    setupServer();
    initDNS();
    server.begin();
    Console.println("Server started");
    initmDNS();
    Console.println("mDNS responder started");
    webSocket.begin();

    webSocket.onEvent([this](uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
        this->onWebSocketEvent(num, type, payload, length);
    });
}

void WirelessMonitor::loop() {
    dnsServer.processNextRequest();
    webSocket.loop();
}

void WirelessMonitor::onWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
    if (type == WStype_TEXT) {
        if (payload != nullptr && length > 0) {  // Ensure payload is not null and has data
            Console.printf("WebSocket[%u] received: %.*s\n", num, (int)length,
                           payload);  // Use length for safer printing
        }
    } else if (type == WStype_CONNECTED) {
        // webSocket.sendTXT(num, logBuffer);
    }
}

void WirelessMonitor::initWiFi() {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(ssid, password);
}

void WirelessMonitor::setupServer() {
    server.on("/", HTTP_GET, serveIndexHtml);          // Serve the embedded HTML
    server.on("/style.css", HTTP_GET, serveStyleCss);  // Serve the embedded CSS
    server.on("/script.js", HTTP_GET, serveScriptJs);  // Serve the embedded JS

    server.addHandler(new CaptivePortalHandler()).setFilter(ON_AP_FILTER);

    server.onNotFound([&](AsyncWebServerRequest* request) { request->send(200, "text/html", captive_html); });
}

void WirelessMonitor::initDNS() {
    dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    dnsServer.setTTL(300);
    dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());
}

void WirelessMonitor::initmDNS() {
    if (!MDNS.begin("serialmonitor")) {
        Console.println("Error setting up MDNS responder!");
    }
}

// CaptivePortalHandler Class Implementation
CaptivePortalHandler::CaptivePortalHandler() {}

CaptivePortalHandler::~CaptivePortalHandler() {}

bool CaptivePortalHandler::canHandle(AsyncWebServerRequest* request) {
    // Handle all requests
    return true;
}

void CaptivePortalHandler::handleRequest(AsyncWebServerRequest* request) {
    // Serve a simple HTML page
    request->send(200, "text/html", captive_html);
}
