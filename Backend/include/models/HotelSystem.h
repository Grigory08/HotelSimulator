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
    
    std::map<RoomType, int> bookings;
    std::map<RoomType, int> requests;
    int totalBookings;
    int totalRequests;
    
    double totalRevenue;
    double dailyRevenue;
    std::map<RoomType, int> roomFrequencies;

public:
    HotelSystem(int totalRooms, int days);
    HotelSystem(int luxRooms, int doubleRooms, int singleRooms, int sofaRooms, int days);
    
    void initializeRooms(int totalRooms);
    void initializeRooms(int luxRooms, int doubleRooms, int singleRooms, int sofaRooms);
    void initializeFrequencies();
    
    void processDay();
    void showStatus() const;
    void showStatistics() const;
    void resetStatistics();

    std::vector<Room*> getAvailableRooms() const;
    std::vector<Room*> getAllRooms() const;
    Room* findRoom(int roomNumber);
    bool bookRoom(int roomNumber);
    bool checkIn(int roomNumber, const std::string& guestName, int days);
    bool checkOut(int roomNumber);
    
    double getTotalRevenue() const;
    double getDailyRevenue() const;
    int getTotalRequests() const;
    int getCurrentDay() const;
    std::map<RoomType, int> getRoomFrequencies() const;
    int getTotalBookings() const { return totalBookings; }
    
    void updatePrices(const std::map<RoomType, double>& newPrices);
    void updateFrequencies(const std::map<RoomType, int>& newFrequencies);
    
private:
    void freeExpiredRooms();
    void generateAndProcessRequests();
    Room* findAvailableRoom(RoomType type);
    RoomType getRandomRoomType();
    RoomType getRandomRoomTypeWithFrequency();
    std::string generateGuestName();
};

#endif