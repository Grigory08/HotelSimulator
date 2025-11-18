#pragma once
#include <winsock2.h>
#include <string>
#include <vector>
#include "../../include/models/HotelSystem.h"
#include "../../lib/json.hpp"

using json = nlohmann::json;

class ApiServer {
private:
    HotelSystem* hotelSystem_;
    SOCKET serverSocket_;
    bool running_;
    int currentDay_;
    bool hotelInitialized_;

    void handle_client(SOCKET clientSocket);
    std::string handle_api_request(const std::string& path, const std::string& method, const std::string& body);
    std::string get_json_response(const std::string& data, int status = 200);
    
    json serialize_room(const Room* room);

public:
    ApiServer(short port);
    ~ApiServer();
    void run();
    void stop();
    bool check_hotel_initialized();
};