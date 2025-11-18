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

ApiServer::ApiServer(short port) 
    : hotelSystem_(nullptr), serverSocket_(INVALID_SOCKET), running_(false), 
      currentDay_(1), hotelInitialized_(false) {
    
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        throw std::runtime_error("WSAStartup failed");
    }
    
    serverSocket_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSocket_ == INVALID_SOCKET) {
        WSACleanup();
        throw std::runtime_error("Socket creation failed");
    }
    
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
    
    std::cout << "  API Server started on port " << port << std::endl;
}

ApiServer::~ApiServer() {
    stop();
    if (hotelSystem_) {
        delete hotelSystem_;
    }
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
        
        std::istringstream iss(request);
        std::string method, path, line;
        std::map<std::string, std::string> headers;
        std::string body;
        
        iss >> method >> path;
        
        while (std::getline(iss, line) && line != "\r" && !line.empty()) {
            size_t colon = line.find(':');
            if (colon != std::string::npos) {
                std::string key = line.substr(0, colon);
                std::string value = line.substr(colon + 1);
                value.erase(0, value.find_first_not_of(" \t\r\n"));
                value.erase(value.find_last_not_of(" \t\r\n") + 1);
                headers[key] = value;
            }
        }
        
        if (headers.count("Content-Length")) {
            int contentLength = std::stoi(headers["Content-Length"]);
            if (contentLength > 0 && contentLength < sizeof(buffer) - bytesReceived) {
                body = std::string(buffer + (request.find("\r\n\r\n") + 4), contentLength);
            }
        }
        
        std::cout << "  Request: " << method << " " << path << std::endl;
        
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

bool ApiServer::check_hotel_initialized() {
    if (!hotelInitialized_ || !hotelSystem_) {
        return false;
    }
    return true;
}

std::string ApiServer::handle_api_request(const std::string& path, const std::string& method, const std::string& body) {
    // CORS headers
    std::string cors_headers = "Access-Control-Allow-Origin: *\r\n"
                              "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
                              "Access-Control-Allow-Headers: Content-Type\r\n";
    
    if (method == "OPTIONS") {
        return "HTTP/1.1 200 OK\r\n" + cors_headers + "\r\n";
    }
    
    try {
        if (path == "/api/hotel/initialize" && method == "POST") {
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
            
            int luxRooms = requestJson.value("luxRooms", 0);
            int doubleRooms = requestJson.value("doubleRooms", 0);
            int singleRooms = requestJson.value("singleRooms", 0);
            int sofaRooms = requestJson.value("sofaRooms", 0);
            
            // Получаем цены из запроса
            double luxPrice = requestJson.value("luxPrice", 5000.0);
            double doublePrice = requestJson.value("doublePrice", 3000.0);
            double singlePrice = requestJson.value("singlePrice", 2000.0);
            double sofaPrice = requestJson.value("sofaPrice", 4000.0);
            
            // Получаем частоты из запроса
            int luxFrequency = requestJson.value("luxFrequency", 20);
            int doubleFrequency = requestJson.value("doubleFrequency", 30);
            int singleFrequency = requestJson.value("singleFrequency", 30);
            int sofaFrequency = requestJson.value("sofaFrequency", 20);
            
            int totalRooms = luxRooms + doubleRooms + singleRooms + sofaRooms;
            
            if (totalRooms == 0) {
                json errorResponse = {
                    {"success", false},
                    {"error", "Должен быть хотя бы один номер"}
                };
                return get_json_response(errorResponse.dump(), 400);
            }
            
            if (hotelSystem_) {
                delete hotelSystem_;
            }
            
            // Создаем отель
            hotelSystem_ = new HotelSystem(luxRooms, doubleRooms, singleRooms, sofaRooms, 90);
            
            // Устанавливаем цены
            std::map<RoomType, double> prices;
            prices[RoomType::LUX] = luxPrice;
            prices[RoomType::DOUBLE] = doublePrice;
            prices[RoomType::SINGLE] = singlePrice;
            prices[RoomType::DOUBLE_SOFA] = sofaPrice;
            hotelSystem_->updatePrices(prices);
            
            // Устанавливаем частоты
            std::map<RoomType, int> frequencies;
            frequencies[RoomType::LUX] = luxFrequency;
            frequencies[RoomType::DOUBLE] = doubleFrequency;
            frequencies[RoomType::SINGLE] = singleFrequency;
            frequencies[RoomType::DOUBLE_SOFA] = sofaFrequency;
            hotelSystem_->updateFrequencies(frequencies);
            
            hotelInitialized_ = true;
            currentDay_ = 1;
            
            json response = {
                {"success", true},
                {"message", "Отель успешно инициализирован"},
                {"totalRooms", totalRooms},
                {"roomDistribution", {
                    {"lux", luxRooms},
                    {"double", doubleRooms},
                    {"single", singleRooms},
                    {"sofa", sofaRooms}
                }},
                {"prices", {
                    {"lux", luxPrice},
                    {"double", doublePrice},
                    {"single", singlePrice},
                    {"sofa", sofaPrice}
                }},
                {"frequencies", {
                    {"lux", luxFrequency},
                    {"double", doubleFrequency},
                    {"single", singleFrequency},
                    {"sofa", sofaFrequency}
                }},
                {"currentDay", currentDay_}
            };
            
            return get_json_response(response.dump());
        }
        else if (path == "/api/hotel/status" && method == "GET") {
            json response = {
                {"success", true},
                {"initialized", hotelInitialized_},
                {"currentDay", currentDay_}
            };
            
            if (hotelInitialized_ && hotelSystem_) {
                auto allRooms = hotelSystem_->getAllRooms();
                response["totalRooms"] = allRooms.size();
                
                int occupiedRooms = 0;
                for (const auto& room : allRooms) {
                    if (room->isOccupied()) occupiedRooms++;
                }
                response["occupiedRooms"] = occupiedRooms;
                response["availableRooms"] = allRooms.size() - occupiedRooms;
            }
            
            return get_json_response(response.dump());
        }
        
        if (!check_hotel_initialized()) {
            json errorResponse = {
                {"success", false},
                {"error", "Отель не инициализирован. Сначала настройте конфигурацию номеров."},
                {"code", "HOTEL_NOT_INITIALIZED"}
            };
            return get_json_response(errorResponse.dump(), 400);
        }
        
        if (path == "/api/rooms" && method == "GET") {
            auto allRooms = hotelSystem_->getAllRooms();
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
            auto availableRooms = hotelSystem_->getAvailableRooms();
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
            
            bool success = hotelSystem_->bookRoom(roomNumber);
            if (success) {
                bool checkedIn = hotelSystem_->checkIn(roomNumber, guestName, days);
                if (checkedIn) {
                    Room* room = hotelSystem_->findRoom(roomNumber);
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
            hotelSystem_->processDay();
            currentDay_++;
            
            json response = {
                {"success", true},
                {"message", "День успешно симулирован"},
                {"currentDay", currentDay_}
            };
                
            return get_json_response(response.dump());
        }
        else if (path == "/api/status" && method == "GET") {
            json status = {
                {"currentDay", currentDay_},
                {"system", "Hotel Management System"},
                {"version", "1.0"},
                {"hotelInitialized", hotelInitialized_}
            };
            
            json response = {
                {"success", true},
                {"status", status}
            };
                
            return get_json_response(response.dump());
        }
        
        else if (path == "/api/admin/statistics" && method == "GET") {
            auto allRooms = hotelSystem_->getAllRooms();
            
            int totalRooms = allRooms.size();
            int occupiedRooms = 0;
            double totalRevenue = hotelSystem_->getTotalRevenue();
            double dailyRevenue = hotelSystem_->getDailyRevenue();
            json currentBookings = json::array();
            json roomTypeStats = json::object();
            
            // Инициализируем статистику по типам комнат
            roomTypeStats["Lux"] = {{"total", 0}, {"occupied", 0}, {"revenue", 0.0}, {"frequency", 0}};
            roomTypeStats["Double"] = {{"total", 0}, {"occupied", 0}, {"revenue", 0.0}, {"frequency", 0}};
            roomTypeStats["Single"] = {{"total", 0}, {"occupied", 0}, {"revenue", 0.0}, {"frequency", 0}};
            roomTypeStats["Dobule sofa"] = {{"total", 0}, {"occupied", 0}, {"revenue", 0.0}, {"frequency", 0}};
            
            // Получаем текущие частоты
            auto frequencies = hotelSystem_->getRoomFrequencies();
            for (const auto& [type, freq] : frequencies) {
                std::string typeStr;
                switch(type) {
                    case RoomType::LUX: typeStr = "Lux"; break;
                    case RoomType::DOUBLE: typeStr = "Double"; break;
                    case RoomType::SINGLE: typeStr = "Single"; break;
                    case RoomType::DOUBLE_SOFA: typeStr = "Dobule sofa"; break;
                    default: continue;
                }
                roomTypeStats[typeStr]["frequency"] = freq;
            }
            
            // Считаем статистику по комнатам и активные бронирования
            for (const auto& room : allRooms) {
                std::string type = room->getTypeString();
                
                roomTypeStats[type]["total"] = roomTypeStats[type]["total"].get<int>() + 1;
                
                // Комната считается занятой только если срок брони еще не истек
                bool isCurrentlyOccupied = room->isOccupied() && room->getOccupiedUntil() > currentDay_;
                if (isCurrentlyOccupied) {
                    occupiedRooms++;
                    roomTypeStats[type]["occupied"] = roomTypeStats[type]["occupied"].get<int>() + 1;
                    
                    // Правильный расчет дат
                    
                    int checkInDay = room->getCheckInDay();
                    int checkOutDay = room->getOccupiedUntil();
                    int remainingDays = checkOutDay - currentDay_;
                    int totalStayDays = checkOutDay - checkInDay;
                                        
                    // Проверка корректности дат
                    if (checkInDay < 0) {
                        checkInDay = 0; // Минимальный день - 0
                    }
                    
                    double totalRevenueForStay = room->calculateCost(totalStayDays);
                    double paidRevenue = room->calculateCost(totalStayDays - remainingDays);
                    double remainingRevenue = room->calculateCost(remainingDays);
                    
                    json booking = {
                        {"roomNumber", room->getNumber()},
                        {"roomType", type},
                        {"guestName", room->getGuestName()},
                        {"checkInDay", checkInDay},
                        {"checkOutDay", checkOutDay},
                        {"remainingDays", remainingDays},
                        {"pricePerDay", room->getPrice()},
                        {"totalRevenue", totalRevenueForStay},
                        {"paidRevenue", paidRevenue},
                        {"remainingRevenue", remainingRevenue}
                    };
                    currentBookings.push_back(booking);
                    
                    // Добавляем выручку за уже оплаченные дни
                    roomTypeStats[type]["revenue"] = roomTypeStats[type]["revenue"].get<double>() + paidRevenue;
                }
            }
            
            double occupancyRate = totalRooms > 0 ? (occupiedRooms * 100.0) / totalRooms : 0;
            
            json statistics = {
                {"totalRooms", totalRooms},
                {"occupiedRooms", occupiedRooms},
                {"availableRooms", totalRooms - occupiedRooms},
                {"occupancyRate", std::round(occupancyRate * 10) / 10},
                {"totalRevenue", totalRevenue},
                {"dailyRevenue", dailyRevenue},
                {"totalRequests", hotelSystem_->getTotalRequests()},
                {"successfulBookings", hotelSystem_->getTotalBookings()},
                {"currentDay", currentDay_},
                {"roomTypeStats", roomTypeStats},
                {"currentBookings", currentBookings}
            };
            
            json response = {
                {"success", true},
                {"statistics", statistics}
            };
                
            return get_json_response(response.dump());
        }

        else if (path == "/api/hotel/current-config" && method == "GET") {
            if (!check_hotel_initialized()) {
                json errorResponse = {
                    {"success", false},
                    {"error", "Отель не инициализирован"}
                };
                return get_json_response(errorResponse.dump(), 400);
            }
            
            // Получаем текущие цены из комнат
            auto allRooms = hotelSystem_->getAllRooms();
            std::map<RoomType, double> currentPrices;
            std::map<RoomType, int> currentFrequencies = hotelSystem_->getRoomFrequencies();
            
            for (const auto& room : allRooms) {
                RoomType type = room->getType();
                if (currentPrices.find(type) == currentPrices.end()) {
                    currentPrices[type] = room->getPrice();
                }
            }
            
            json pricesJson;
            json frequenciesJson;
            
            for (const auto& [type, price] : currentPrices) {
                std::string typeStr;
                switch(type) {
                    case RoomType::LUX: typeStr = "lux"; break;
                    case RoomType::DOUBLE: typeStr = "double"; break;
                    case RoomType::SINGLE: typeStr = "single"; break;
                    case RoomType::DOUBLE_SOFA: typeStr = "sofa"; break;
                    default: continue;
                }
                pricesJson[typeStr] = price;
            }
            
            for (const auto& [type, freq] : currentFrequencies) {
                std::string typeStr;
                switch(type) {
                    case RoomType::LUX: typeStr = "lux"; break;
                    case RoomType::DOUBLE: typeStr = "double"; break;
                    case RoomType::SINGLE: typeStr = "single"; break;
                    case RoomType::DOUBLE_SOFA: typeStr = "sofa"; break;
                    default: continue;
                }
                frequenciesJson[typeStr] = freq;
            }
            
            json response = {
                {"success", true},
                {"config", {
                    {"prices", pricesJson},
                    {"frequencies", frequenciesJson}
                }}
            };
            
            return get_json_response(response.dump());
        }
        
        else if (path == "/api/admin/checkout" && method == "POST") {
            // Check out a guest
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
            
            if (roomNumber == 0) {
                json errorResponse = {
                    {"success", false},
                    {"error", "Room number is required"}
                };
                return get_json_response(errorResponse.dump(), 400);
            }
            
            bool success = hotelSystem_->checkOut(roomNumber);
            if (success) {
                json response = {
                    {"success", true},
                    {"message", "Гость успешно выселен из комнаты " + std::to_string(roomNumber)}
                };
                return get_json_response(response.dump());
            } else {
                json errorResponse = {
                    {"success", false},
                    {"error", "Не удалось выселить гостя. Комната может быть уже свободна."}
                };
                return get_json_response(errorResponse.dump(), 400);
            }
        }
        else if (path == "/api/hotel/update-config" && method == "POST") {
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
            
            // Обновляем цены только для свободных комнат
            if (requestJson.contains("prices")) {
                auto prices = requestJson["prices"];
                std::map<RoomType, double> newPrices;
                
                if (prices.contains("lux")) newPrices[RoomType::LUX] = prices["lux"];
                if (prices.contains("double")) newPrices[RoomType::DOUBLE] = prices["double"];
                if (prices.contains("single")) newPrices[RoomType::SINGLE] = prices["single"];
                if (prices.contains("sofa")) newPrices[RoomType::DOUBLE_SOFA] = prices["sofa"];
                
                // Обновляем цены только для свободных комнат
                auto allRooms = hotelSystem_->getAllRooms();
                for (auto& room : allRooms) {
                    if (!room->isOccupied()) { // Только свободные комнаты
                        auto it = newPrices.find(room->getType());
                        if (it != newPrices.end()) {
                            room->setPrice(it->second);
                        }
                    }
                }
            }
            
            // Обновляем частоты
            if (requestJson.contains("frequencies")) {
                auto frequencies = requestJson["frequencies"];
                std::map<RoomType, int> newFrequencies;
                
                if (frequencies.contains("lux")) newFrequencies[RoomType::LUX] = frequencies["lux"];
                if (frequencies.contains("double")) newFrequencies[RoomType::DOUBLE] = frequencies["double"];
                if (frequencies.contains("single")) newFrequencies[RoomType::SINGLE] = frequencies["single"];
                if (frequencies.contains("sofa")) newFrequencies[RoomType::DOUBLE_SOFA] = frequencies["sofa"];
                
                hotelSystem_->updateFrequencies(newFrequencies);
            }
            
            json response = {
                {"success", true},
                {"message", "Configuration updated successfully"}
            };
            
            return get_json_response(response.dump());
        }
        else if (path == "/api/hotel/reset" && method == "POST") {
            hotelSystem_->resetStatistics();
            
            json response = {
                {"success", true},
                {"message", "Simulation reset successfully"}
            };
            
            return get_json_response(response.dump());
        }
        else {
            json endpoints = json::array({
                "GET /api/hotel/status",
                "POST /api/hotel/initialize",
                "GET /api/rooms",
                "GET /api/rooms/available", 
                "POST /api/book",
                "POST /api/simulate/day",
                "GET /api/status",
                "GET /api/admin/statistics",
                "POST /api/admin/checkout"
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