#include <iostream>
#include <memory>
#include <map>
#include <random>
#include <ctime>
#include <iomanip>
#include "../../include/models/HotelSystem.h"

HotelSystem::HotelSystem(int totalRooms, int days) 
    : currentDay(1), simulationDays(days), totalBookings(0), totalRequests(0) {
    initializeRooms(totalRooms);
    showInitialRoomInfo();
}

void HotelSystem::initializeRooms(int totalRooms) {
    int roomNum = 1;
    
    // Распределение комнат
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

void HotelSystem::showInitialRoomInfo() const {
    std::map<RoomType, int> roomCounts;
    std::map<RoomType, double> roomPrices;
    
    // Собираем статистику
    for (const auto& room : rooms) {
        roomCounts[room->getType()]++;
        roomPrices[room->getType()] = room->getPrice();
    }
    
    std::cout << "\n🎯 НОМЕРНОЙ ФОНД ГОСТИНИЦЫ" << std::endl;
    std::cout << "==========================" << std::endl;
    
    for (const auto& [type, count] : roomCounts) {
        double price = roomPrices[type];
        int percentage = (count * 100) / rooms.size();
        
        std::cout << "🏠 " << Room(0, type, 0).getTypeString() 
                  << " - " << count << " шт. (" << percentage << "%)"
                  << " - " << price << " у.е./день" << std::endl;
    }
    
    std::cout << "==========================" << std::endl;
    std::cout << "Всего номеров: " << rooms.size() << std::endl;
}

void HotelSystem::processDay() {
    std::cout << "\n=== День " << currentDay << " ===" << std::endl;
    
    freeExpiredRooms();
    generateAndProcessRequests();
    showStatus();
    
    currentDay++;
}

void HotelSystem::freeExpiredRooms() {
    for (auto& room : rooms) {
        if (room->isOccupied() && room->getOccupiedUntil() < currentDay) {
            std::cout << "🔓 Освобождена комната №" << room->getNumber() 
                      << " (" << room->getTypeString() << ")" << std::endl;
            room->freeRoom();
        }
    }
}

void HotelSystem::generateAndProcessRequests() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> requestDist(0, 3); // 0-3 заявок в день
    
    int requestCount = requestDist(gen);
    
    for (int i = 0; i < requestCount; i++) {
        RoomType requestedType = getRandomRoomType();
        std::string guestName = generateGuestName();
        int duration = 1 + (rand() % 7); // 1-7 дней
        
        totalRequests++;
        requests[requestedType]++;
        
        std::cout << "\n📋 Заявка: " << guestName 
                  << " хочет " << Room(0, requestedType, 0).getTypeString()
                  << " на " << duration << " дней" << std::endl;
        
        Room* availableRoom = findAvailableRoom(requestedType);
        if (availableRoom) {
            if (availableRoom->occupy(guestName, duration, currentDay)) {
                double cost = availableRoom->calculateCost(duration);
                std::cout << "✅ Заселен в комнату №" << availableRoom->getNumber()
                          << " (" << availableRoom->getTypeString() << ")"
                          << ", стоимость: " << cost << " у.е." << std::endl;
                totalBookings++;
                bookings[requestedType]++;
            }
        } else {
            std::cout << "❌ Нет подходящих комнат" << std::endl;
        }
    }
}

Room* HotelSystem::findAvailableRoom(RoomType type) {
    // Сначала ищем точное соответствие
    for (auto& room : rooms) {
        if (room->getType() == type && !room->isOccupied()) {
            return room.get();
        }
    }
    
    // Альтернативы для одноместных
    if (type == RoomType::SINGLE) {
        for (auto& room : rooms) {
            if (room->getType() == RoomType::DOUBLE_SOFA && !room->isOccupied()) {
                std::cout << "💡 Использован двухместный с диваном как одноместный (скидка 30%)" << std::endl;
                return room.get();
            }
        }
    }
    
    return nullptr;
}

RoomType HotelSystem::getRandomRoomType() {
    int random = rand() % 10;
    if (random < 3) return RoomType::SINGLE;      // 30%
    if (random < 6) return RoomType::DOUBLE;      // 30%
    if (random < 8) return RoomType::DOUBLE_SOFA; // 20%
    return RoomType::LUX;                         // 20%
}

std::string HotelSystem::generateGuestName() {
    std::vector<std::string> names = {"Иван", "Мария", "Петр", "Анна", "Сергей", "Ольга", "Дмитрий", "Елена"};
    std::vector<std::string> surnames = {"Иванов", "Петров", "Сидоров", "Кузнецов", "Смирнов", "Васильев", "Попов"};
    return names[rand() % names.size()] + " " + surnames[rand() % surnames.size()];
}

void HotelSystem::showStatus() const {
    int freeRooms = 0;
    int occupiedRooms = 0;
    
    std::cout << "\n📊 Текущее состояние гостиницы:" << std::endl;
    std::cout << "----------------------------" << std::endl;
    
    for (auto& room : rooms) {
        if (room->isOccupied()) {
            std::cout << "🔒 №" << room->getNumber() << " (" << room->getTypeString() 
                      << ") - " << room->getGuestName() 
                      << " до дня " << room->getOccupiedUntil() << std::endl;
            occupiedRooms++;
        } else {
            freeRooms++;
        }
    }
    
    std::cout << "----------------------------" << std::endl;
    std::cout << "Свободно: " << freeRooms << " | Занято: " << occupiedRooms 
              << " | Всего: " << rooms.size() << std::endl;
    
    // Процент загрузки
    double occupancyRate = (occupiedRooms * 100.0) / rooms.size();
    std::cout << "Загрузка: " << std::fixed << std::setprecision(1) << occupancyRate << "%" << std::endl;
}

void HotelSystem::showStatistics() const {
    std::cout << "\n=== ФИНАЛЬНАЯ СТАТИСТИКА ===" << std::endl;
    std::cout << "=============================" << std::endl;
    std::cout << "Всего заявок: " << totalRequests << std::endl;
    std::cout << "Успешных бронирований: " << totalBookings << std::endl;
    
    double successRate = (totalRequests > 0) ? (totalBookings * 100.0 / totalRequests) : 0;
    std::cout << "Процент успеха: " << std::fixed << std::setprecision(1) << successRate << "%" << std::endl;
    
    std::cout << "\n📈 По типам комнат:" << std::endl;
    std::cout << "------------------" << std::endl;
    
    for (const auto& [type, count] : requests) {
        auto bookingsIt = bookings.find(type);
        int successfulBookings = (bookingsIt != bookings.end()) ? bookingsIt->second : 0;
        double typeSuccessRate = (count > 0) ? (successfulBookings * 100.0 / count) : 0;
        
        std::cout << Room(0, type, 0).getTypeString() << ": "
                  << successfulBookings << "/" << count << " заявок (" 
                  << std::fixed << std::setprecision(1) << typeSuccessRate << "%)" << std::endl;
    }
    
    // Общая статистика по загрузке
    std::cout << "\n💼 Эффективность работы:" << std::endl;
    std::cout << "----------------------" << std::endl;
    std::cout << "Дней моделирования: " << simulationDays << std::endl;
    std::cout << "Среднее заявок в день: " << std::fixed << std::setprecision(1) 
              << (totalRequests * 1.0 / simulationDays) << std::endl;
    std::cout << "Среднее бронирований в день: " << std::fixed << std::setprecision(1)
              << (totalBookings * 1.0 / simulationDays) << std::endl;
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
        return room->occupy(guestName, days, currentDay);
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