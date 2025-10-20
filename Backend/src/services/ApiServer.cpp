#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <map>
#include <winsock2.h>
#include <ws2tcpip.h>
#include "../../include/services/ApiServer.h"
#include "../../lib/json.hpp"

using json = nlohmann::json;

ApiServer::ApiServer(short port, HotelSystem& hotelSystem) 
    : hotelSystem_(hotelSystem), serverSocket_(INVALID_SOCKET), running_(false), currentDay_(1) {
    
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        throw std::runtime_error("WSAStartup failed");
    }
    
    serverSocket_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSocket_ == INVALID_SOCKET) {
        WSACleanup();
        throw std::runtime_error("Socket creation failed");
    }
    
    // Allow socket reuse
    int enable = 1;
    setsockopt(serverSocket_, SOL_SOCKET, SO_REUSEADDR, (char*)&enable, sizeof(enable));
    
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);
    
    if (bind(serverSocket_, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        closesocket(serverSocket_);
        WSACleanup();
        throw std::runtime_error("Bind failed on port " + std::to_string(port));
    }
    
    if (listen(serverSocket_, SOMAXCONN) == SOCKET_ERROR) {
        closesocket(serverSocket_);
        WSACleanup();
        throw std::runtime_error("Listen failed");
    }
    
    std::cout << "🎯 API Server started on port " << port << std::endl;
}

ApiServer::~ApiServer() {
    stop();
}

void ApiServer::stop() {
    running_ = false;
    if (serverSocket_ != INVALID_SOCKET) {
        closesocket(serverSocket_);
        serverSocket_ = INVALID_SOCKET;
    }
    WSACleanup();
}

void ApiServer::handle_client(SOCKET clientSocket) {
    char buffer[8192];
    int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    
    if (bytesReceived > 0) {
        buffer[bytesReceived] = '\0';
        std::string request(buffer);
        
        // Parse HTTP request
        std::istringstream iss(request);
        std::string method, path, line;
        std::map<std::string, std::string> headers;
        std::string body;
        
        // Parse request line
        iss >> method >> path;
        
        // Parse headers
        while (std::getline(iss, line) && line != "\r" && !line.empty()) {
            size_t colon = line.find(':');
            if (colon != std::string::npos) {
                std::string key = line.substr(0, colon);
                std::string value = line.substr(colon + 1);
                // Trim whitespace
                value.erase(0, value.find_first_not_of(" \t\r\n"));
                value.erase(value.find_last_not_of(" \t\r\n") + 1);
                headers[key] = value;
            }
        }
        
        // Parse body if present
        if (headers.count("Content-Length")) {
            int contentLength = std::stoi(headers["Content-Length"]);
            if (contentLength > 0 && contentLength < sizeof(buffer) - bytesReceived) {
                body = std::string(buffer + (request.find("\r\n\r\n") + 4), contentLength);
            }
        }
        
        std::cout << "📨 Request: " << method << " " << path << std::endl;
        
        std::string response = handle_api_request(path, method, body);
        send(clientSocket, response.c_str(), response.length(), 0);
    }
    
    closesocket(clientSocket);
}

json ApiServer::serialize_room(const Room* room) {
    return json{
        {"number", room->getNumber()},
        {"type", room->getTypeString()},
        {"price", room->getPrice()},
        {"occupied", room->isOccupied()},
        {"guestName", room->getGuestName()},
        {"occupiedUntil", room->getOccupiedUntil()},
        {"available", !room->isOccupied()}
    };
}

std::string ApiServer::handle_api_request(const std::string& path, const std::string& method, const std::string& body) {
    // CORS headers
    std::string cors_headers = "Access-Control-Allow-Origin: *\r\n"
                              "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
                              "Access-Control-Allow-Headers: Content-Type\r\n";
    
    // Handle OPTIONS preflight
    if (method == "OPTIONS") {
        return "HTTP/1.1 200 OK\r\n" + cors_headers + "\r\n";
    }
    
    try {
        if (path == "/api/rooms" && method == "GET") {
            // Get all rooms
            auto allRooms = hotelSystem_.getAllRooms();
            json roomsArray = json::array();
            
            for (const auto& room : allRooms) {
                roomsArray.push_back(serialize_room(room));
            }
            
            json response = {
                {"success", true},
                {"rooms", roomsArray}
            };
                
            return get_json_response(response.dump());
        }
        else if (path == "/api/rooms/available" && method == "GET") {
            // Get only available rooms
            auto availableRooms = hotelSystem_.getAvailableRooms();
            json roomsArray = json::array();
            
            for (const auto& room : availableRooms) {
                roomsArray.push_back(serialize_room(room));
            }
            
            json response = {
                {"success", true},
                {"rooms", roomsArray}
            };
                
            return get_json_response(response.dump());
        }
        else if (path == "/api/book" && method == "POST") {
            // Book a room
            json requestJson;
            try {
                requestJson = json::parse(body);
            } catch (const json::parse_error& e) {
                json errorResponse = {
                    {"success", false},
                    {"error", "Invalid JSON format: " + std::string(e.what())}
                };
                return get_json_response(errorResponse.dump(), 400);
            }
            
            int roomNumber = requestJson.value("roomNumber", 0);
            std::string guestName = requestJson.value("guestName", "");
            int days = requestJson.value("days", 1);
            
            if (roomNumber == 0 || guestName.empty()) {
                json errorResponse = {
                    {"success", false},
                    {"error", "Room number and guest name are required"}
                };
                return get_json_response(errorResponse.dump(), 400);
            }
            
            bool success = hotelSystem_.bookRoom(roomNumber);
            if (success) {
                // Заселяем гостя
                bool checkedIn = hotelSystem_.checkIn(roomNumber, guestName, days);
                if (checkedIn) {
                    Room* room = hotelSystem_.findRoom(roomNumber);
                    double cost = room ? room->calculateCost(days) : 0.0;
                    
                    json bookingDetails = {
                        {"roomNumber", roomNumber},
                        {"guestName", guestName},
                        {"days", days},
                        {"totalCost", cost},
                        {"checkInDay", currentDay_},
                        {"checkOutDay", currentDay_ + days}
                    };
                    
                    json response = {
                        {"success", true},
                        {"message", "Комната успешно забронирована"},
                        {"cost", cost},
                        {"bookingDetails", bookingDetails}
                    };
                        
                    return get_json_response(response.dump());
                }
            }
            
            json errorResponse = {
                {"success", false},
                {"error", "Не удалось забронировать комнату. Возможно, она уже занята."}
            };
                
            return get_json_response(errorResponse.dump(), 400);
        }
        else if (path == "/api/simulate/day" && method == "POST") {
            // Simulate one day
            hotelSystem_.processDay();
            currentDay_++;
            
            json response = {
                {"success", true},
                {"message", "День успешно симулирован"},
                {"currentDay", currentDay_}
            };
                
            return get_json_response(response.dump());
        }
        else if (path == "/api/status" && method == "GET") {
            // Get system status
            json status = {
                {"currentDay", currentDay_},
                {"system", "Hotel Management System"},
                {"version", "1.0"}
            };
            
            json response = {
                {"success", true},
                {"status", status}
            };
                
            return get_json_response(response.dump());
        }
        else if (path == "/api/statistics" && method == "GET") {
            // Get statistics
            json response = {
                {"success", true},
                {"message", "Статистика доступна в консоли сервера"}
            };
                
            return get_json_response(response.dump());
        }
        else {
            json endpoints = json::array({
                "GET /api/rooms",
                "GET /api/rooms/available", 
                "POST /api/book",
                "POST /api/simulate/day",
                "GET /api/status",
                "GET /api/statistics"
            });
            
            json errorResponse = {
                {"success", false},
                {"error", "Endpoint not found: " + path},
                {"availableEndpoints", endpoints}
            };
                
            return get_json_response(errorResponse.dump(), 404);
        }
    }
    catch (const std::exception& e) {
        json errorResponse = {
            {"success", false},
            {"error", std::string("Server error: ") + e.what()}
        };
            
        return get_json_response(errorResponse.dump(), 500);
    }
}

std::string ApiServer::get_json_response(const std::string& data, int status) {
    std::string status_text;
    switch(status) {
        case 200: status_text = "OK"; break;
        case 400: status_text = "Bad Request"; break;
        case 404: status_text = "Not Found"; break;
        case 500: status_text = "Internal Server Error"; break;
        default: status_text = "OK";
    }
    
    std::stringstream response;
    response << "HTTP/1.1 " << status << " " << status_text << "\r\n"
             << "Content-Type: application/json\r\n"
             << "Access-Control-Allow-Origin: *\r\n"
             << "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
             << "Access-Control-Allow-Headers: Content-Type\r\n"
             << "Content-Length: " << data.length() << "\r\n"
             << "\r\n"
             << data;
    
    return response.str();
}

void ApiServer::run() {
    running_ = true;
    std::cout << "🏨 Hotel Management API Server is running!" << std::endl;
    std::cout << "📍 Available at: http://localhost:8080" << std::endl;
    
    while (running_) {
        SOCKET clientSocket = accept(serverSocket_, NULL, NULL);
        if (clientSocket != INVALID_SOCKET) {
            std::thread client_thread(&ApiServer::handle_client, this, clientSocket);
            client_thread.detach();
        } else {
            if (running_) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
    }
}