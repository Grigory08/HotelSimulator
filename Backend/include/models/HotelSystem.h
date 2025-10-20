#ifndef HOTELSYSTEM_H
#define HOTELSYSTEM_H

#include "Room.h"
#include "SingleRoom.h"
#include "DoubleRoom.h"
#include "DoubleSofaRoom.h"
#include "LuxRoom.h"
#include <vector>
#include <memory>
#include <map>
#include <random>

class HotelSystem {
private:
    std::vector<std::unique_ptr<Room>> rooms;
    int currentDay;
    int simulationDays;
    
    // Статистика
    std::map<RoomType, int> bookings;
    std::map<RoomType, int> requests;
    int totalBookings;
    int totalRequests;

public:
    HotelSystem(int totalRooms, int days);
    void initializeRooms(int totalRooms);
    void showInitialRoomInfo() const;
    void processDay();
    void showStatus() const;
    void showStatistics() const;
    
    // ДОБАВЛЕННЫЕ МЕТОДЫ ДЛЯ API
    std::vector<Room*> getAvailableRooms() const;
    std::vector<Room*> getAllRooms() const;
    Room* findRoom(int roomNumber);
    bool bookRoom(int roomNumber);
    bool checkIn(int roomNumber, const std::string& guestName, int days);
    bool checkOut(int roomNumber);
    
private:
    void freeExpiredRooms();
    void generateAndProcessRequests();
    Room* findAvailableRoom(RoomType type);
    RoomType getRandomRoomType();
    std::string generateGuestName();
};

#endif