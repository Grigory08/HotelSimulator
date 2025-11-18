#include <iostream>
#include <memory>
#include <map>
#include <random>
#include <ctime>
#include <iomanip>
#include "../../include/models/HotelSystem.h"

HotelSystem::HotelSystem(int totalRooms, int days) 
    : currentDay(1), simulationDays(days), totalBookings(0), totalRequests(0),
      totalRevenue(0.0), dailyRevenue(0.0) {
    initializeRooms(totalRooms);
    initializeFrequencies();
}

HotelSystem::HotelSystem(int luxRooms, int doubleRooms, int singleRooms, int sofaRooms, int days) 
    : currentDay(1), simulationDays(days), totalBookings(0), totalRequests(0),
      totalRevenue(0.0), dailyRevenue(0.0) {
    initializeRooms(luxRooms, doubleRooms, singleRooms, sofaRooms);
    initializeFrequencies();
}

void HotelSystem::initializeFrequencies() {
    roomFrequencies[RoomType::LUX] = 20;
    roomFrequencies[RoomType::DOUBLE] = 30;
    roomFrequencies[RoomType::SINGLE] = 30;
    roomFrequencies[RoomType::DOUBLE_SOFA] = 20;
}

void HotelSystem::updatePrices(const std::map<RoomType, double>& newPrices) {
    for (auto& room : rooms) {
        auto it = newPrices.find(room->getType());
        if (it != newPrices.end()) {
            room->setPrice(it->second);
        }
    }
}

void HotelSystem::updateFrequencies(const std::map<RoomType, int>& newFrequencies) {
    roomFrequencies = newFrequencies;
}

void HotelSystem::initializeRooms(int luxRooms, int doubleRooms, int singleRooms, int sofaRooms) {
    int roomNum = 1;
    
    for (int i = 0; i < luxRooms; i++) {
        rooms.push_back(std::make_unique<LuxRoom>(roomNum++));
    }
    for (int i = 0; i < doubleRooms; i++) {
        rooms.push_back(std::make_unique<DoubleRoom>(roomNum++));
    }
    for (int i = 0; i < singleRooms; i++) {
        rooms.push_back(std::make_unique<SingleRoom>(roomNum++));
    }
    for (int i = 0; i < sofaRooms; i++) {
        rooms.push_back(std::make_unique<DoubleSofaRoom>(roomNum++));
    }
}

void HotelSystem::initializeRooms(int totalRooms) {
    int roomNum = 1;
    
    for (int i = 0; i < totalRooms * 0.2; i++) {
        rooms.push_back(std::make_unique<LuxRoom>(roomNum++));
    }
    for (int i = 0; i < totalRooms * 0.2; i++) {
        rooms.push_back(std::make_unique<DoubleRoom>(roomNum++));
    }
    for (int i = 0; i < totalRooms * 0.3; i++) {
        rooms.push_back(std::make_unique<SingleRoom>(roomNum++));
    }
    for (int i = 0; i < totalRooms * 0.3; i++) {
        rooms.push_back(std::make_unique<DoubleSofaRoom>(roomNum++));
    }
}

void HotelSystem::processDay() {
    std::cout << "\n=== Day " << currentDay << " ===" << std::endl;
    
    dailyRevenue = 0.0; // Сбрасываем дневную выручку
    
    freeExpiredRooms();
    generateAndProcessRequests();
    showStatus();
    
    currentDay++;
}

void HotelSystem::freeExpiredRooms() {
    for (auto& room : rooms) {
        if (room->isOccupied() && room->getOccupiedUntil() <= currentDay) {
            std::cout << "Room " << room->getNumber() 
                      << " (" << room->getTypeString() << ") has been freed (expired day " 
                      << room->getOccupiedUntil() << ", current day " << currentDay << ")" << std::endl;
            room->freeRoom();
        }
    }
}

void HotelSystem::generateAndProcessRequests() {
    std::random_device rd;
    std::mt19937 gen(rd());
    
    // Расчет количества свободных комнат
    int availableRooms = 0;
    for (const auto& room : rooms) {
        if (!room->isOccupied()) {
            availableRooms++;
        }
    }
    
    // Генерация количества запросов: 20-30% от свободных комнат
    std::uniform_int_distribution<> percentDist(20, 30);
    int requestPercent = percentDist(gen);
    int requestCount = (availableRooms * requestPercent) / 100;
    
    // Минимум 1 запрос, если есть свободные комнаты
    if (availableRooms > 0 && requestCount == 0) {
        requestCount = 1;
    }
    
    // Максимум не больше свободных комнат
    requestCount = std::min(requestCount, availableRooms);
    
    std::uniform_int_distribution<> durationDist(1, 7);
    
    std::cout << "=== Day " << currentDay << " ===" << std::endl;
    std::cout << "Available rooms: " << availableRooms << std::endl;
    std::cout << "Generating " << requestCount << " requests (" << requestPercent << "% of available rooms)" << std::endl;
    
    double dayRevenue = 0.0;
    
    for (int i = 0; i < requestCount; i++) {
        RoomType requestedType = getRandomRoomTypeWithFrequency();
        std::string guestName = generateGuestName();
        int duration = durationDist(gen);
        
        totalRequests++;
        requests[requestedType]++;
        
        std::cout << "Request " << (i+1) << ": " << guestName 
                  << " wants " << Room(0, requestedType).getTypeString()
                  << " for " << duration << " days" << std::endl;
        
        Room* availableRoom = findAvailableRoom(requestedType);
        if (availableRoom) {
            // Бронируем с текущего дня на duration дней
            if (availableRoom->occupy(guestName, duration, currentDay)) {
                double cost = availableRoom->calculateCost(duration);
                std::cout << "✓ Booked room " << availableRoom->getNumber()
                          << " (" << availableRoom->getTypeString() << ")"
                          << ", cost: " << cost << " units" 
                          << ", check-in: day " << currentDay
                          << ", check-out: day " << availableRoom->getOccupiedUntil() << std::endl;
                totalBookings++;
                bookings[requestedType]++;
                
                // Добавляем к общей и дневной выручке
                totalRevenue += cost;
                dayRevenue += cost;
            }
        } else {
            std::cout << "✗ No suitable rooms available for " 
                      << Room(0, requestedType).getTypeString() << std::endl;
        }
    }
    
    dailyRevenue = dayRevenue;
    std::cout << "Day " << currentDay << " revenue: " << dayRevenue 
              << ", Total revenue: " << totalRevenue << std::endl;
}

RoomType HotelSystem::getRandomRoomTypeWithFrequency() {
    std::random_device rd;
    std::mt19937 gen(rd());
    
    int totalWeight = 0;
    for (const auto& [type, freq] : roomFrequencies) {
        totalWeight += freq;
    }
    
    if (totalWeight == 0) return getRandomRoomType(); // fallback
    
    std::uniform_int_distribution<> dist(0, totalWeight - 1);
    int randomValue = dist(gen);
    int currentWeight = 0;
    
    for (const auto& [type, freq] : roomFrequencies) {
        currentWeight += freq;
        if (randomValue < currentWeight) {
            return type;
        }
    }
    
    return RoomType::SINGLE; // fallback
}

RoomType HotelSystem::getRandomRoomType() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dist(0, 9);
    
    int random = dist(gen);
    if (random < 3) return RoomType::SINGLE;      // 30%
    if (random < 6) return RoomType::DOUBLE;      // 30%
    if (random < 8) return RoomType::DOUBLE_SOFA; // 20%
    return RoomType::LUX;                         // 20%
}

Room* HotelSystem::findAvailableRoom(RoomType type) {
    for (auto& room : rooms) {
        if (room->getType() == type && !room->isOccupied()) {
            return room.get();
        }
    }
    
    if (type == RoomType::SINGLE) {
        for (auto& room : rooms) {
            if (room->getType() == RoomType::DOUBLE_SOFA && !room->isOccupied()) {
                std::cout << "Using double sofa room as single room (30% discount)" << std::endl;
                return room.get();
            }
        }
    }
    
    return nullptr;
}

std::string HotelSystem::generateGuestName() {
    std::random_device rd;
    std::mt19937 gen(rd());
    
    std::vector<std::string> names = {"John", "Mary", "Peter", "Anna", "Sergei", "Olga", "Michael", "Helen"};
    std::vector<std::string> surnames = {"Smith", "Johnson", "Williams", "Brown", "Jones", "Miller", "Davis", "Wilson"};
    
    std::uniform_int_distribution<> nameDist(0, names.size() - 1);
    std::uniform_int_distribution<> surnameDist(0, surnames.size() - 1);
    
    return names[nameDist(gen)] + " " + surnames[surnameDist(gen)];
}

void HotelSystem::showStatus() const {
    int freeRooms = 0;
    int occupiedRooms = 0;
    
    std::cout << "\nCurrent hotel status:" << std::endl;
    std::cout << "----------------------------" << std::endl;
    
    for (auto& room : rooms) {
        if (room->isOccupied()) {
            std::cout << "Room " << room->getNumber() << " (" << room->getTypeString() 
                      << ") - " << room->getGuestName() 
                      << " until day " << room->getOccupiedUntil() << std::endl;
            occupiedRooms++;
        } else {
            freeRooms++;
        }
    }
    
    std::cout << "----------------------------" << std::endl;
    std::cout << "Free: " << freeRooms << " | Occupied: " << occupiedRooms 
              << " | Total: " << rooms.size() << std::endl;
    
    double occupancyRate = (occupiedRooms * 100.0) / rooms.size();
    std::cout << "Occupancy: " << std::fixed << std::setprecision(1) << occupancyRate << "%" << std::endl;
    std::cout << "Total Revenue: " << std::fixed << std::setprecision(2) << totalRevenue << " units" << std::endl;
    std::cout << "Daily Revenue: " << std::fixed << std::setprecision(2) << dailyRevenue << " units" << std::endl;
}

void HotelSystem::showStatistics() const {
    std::cout << "\n=== FINAL STATISTICS ===" << std::endl;
    std::cout << "=========================" << std::endl;
    std::cout << "Total requests: " << totalRequests << std::endl;
    std::cout << "Successful bookings: " << totalBookings << std::endl;
    std::cout << "Total revenue: " << std::fixed << std::setprecision(2) << totalRevenue << " units" << std::endl;
    
    double successRate = (totalRequests > 0) ? (totalBookings * 100.0 / totalRequests) : 0;
    std::cout << "Success rate: " << std::fixed << std::setprecision(1) << successRate << "%" << std::endl;
    
    std::cout << "\nBy room type:" << std::endl;
    std::cout << "------------------" << std::endl;
    
    for (const auto& [type, count] : requests) {
        auto bookingsIt = bookings.find(type);
        int successfulBookings = (bookingsIt != bookings.end()) ? bookingsIt->second : 0;
        double typeSuccessRate = (count > 0) ? (successfulBookings * 100.0 / count) : 0;
        
        std::cout << Room(0, type).getTypeString() << ": "
                  << successfulBookings << "/" << count << " requests (" 
                  << std::fixed << std::setprecision(1) << typeSuccessRate << "%)" << std::endl;
    }
    
    std::cout << "\nFrequencies:" << std::endl;
    std::cout << "----------------------" << std::endl;
    for (const auto& [type, freq] : roomFrequencies) {
        std::cout << Room(0, type).getTypeString() << ": " << freq << "%" << std::endl;
    }
    
    std::cout << "\nPerformance:" << std::endl;
    std::cout << "----------------------" << std::endl;
    std::cout << "Simulation days: " << simulationDays << std::endl;
    std::cout << "Average requests per day: " << std::fixed << std::setprecision(1) 
              << (totalRequests * 1.0 / simulationDays) << std::endl;
    std::cout << "Average bookings per day: " << std::fixed << std::setprecision(1)
              << (totalBookings * 1.0 / simulationDays) << std::endl;
    std::cout << "Average revenue per day: " << std::fixed << std::setprecision(2)
              << (totalRevenue * 1.0 / simulationDays) << " units" << std::endl;
}

std::vector<Room*> HotelSystem::getAvailableRooms() const {
    std::vector<Room*> availableRooms;
    for (const auto& room : rooms) {
        if (!room->isOccupied()) {
            availableRooms.push_back(room.get());
        }
    }
    return availableRooms;
}

std::vector<Room*> HotelSystem::getAllRooms() const {
    std::vector<Room*> allRooms;
    for (const auto& room : rooms) {
        allRooms.push_back(room.get());
    }
    return allRooms;
}

Room* HotelSystem::findRoom(int roomNumber) {
    for (auto& room : rooms) {
        if (room->getNumber() == roomNumber) {
            return room.get();
        }
    }
    return nullptr;
}

bool HotelSystem::bookRoom(int roomNumber) {
    Room* room = findRoom(roomNumber);
    if (room && !room->isOccupied()) {
        return true;
    }
    return false;
}

bool HotelSystem::checkIn(int roomNumber, const std::string& guestName, int days) {
    Room* room = findRoom(roomNumber);
    if (room && !room->isOccupied()) {
        bool success = room->occupy(guestName, days, currentDay);
        if (success) {
            double cost = room->calculateCost(days);
            totalRevenue += cost;
            dailyRevenue += cost;
            std::cout << "Check-in: Room " << roomNumber << " for " << days 
                      << " days, cost: " << cost << ", total revenue: " << totalRevenue << std::endl;
        }
        return success;
    }
    return false;
}

bool HotelSystem::checkOut(int roomNumber) {
    Room* room = findRoom(roomNumber);
    if (room && room->isOccupied()) {
        room->freeRoom();
        return true;
    }
    return false;
}

// Новые методы для получения данных о частотах
std::map<RoomType, int> HotelSystem::getRoomFrequencies() const {
    return roomFrequencies;
}

double HotelSystem::getTotalRevenue() const {
    return totalRevenue;
}

double HotelSystem::getDailyRevenue() const {
    return dailyRevenue;
}

int HotelSystem::getTotalRequests() const {
    return totalRequests;
}

int HotelSystem::getCurrentDay() const {
    return currentDay;
}

// Метод сброса статистики (но не конфигурации)
void HotelSystem::resetStatistics() {
    currentDay = 1;
    totalBookings = 0;
    totalRequests = 0;
    totalRevenue = 0.0;
    dailyRevenue = 0.0;
    requests.clear();
    bookings.clear();
    
    // Освобождаем все комнаты
    for (auto& room : rooms) {
        room->freeRoom();
    }
}