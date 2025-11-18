#ifndef ROOM_H
#define ROOM_H

#include <string>

enum class RoomType {
    LUX,
    SEMI_LUX,
    SINGLE,
    DOUBLE,
    DOUBLE_SOFA
};

class Room {
protected:
    int number;
    RoomType type;
    double price;
    bool occupied;
    std::string guestName;
    int occupiedUntil;
    int checkInDay;

public:
    Room(int num, RoomType t);
    Room(int num, RoomType t, double p);
    Room(int num, RoomType t, double p, int price);
    void setPrice(double newPrice);
    virtual ~Room() = default;
    
    // Геттеры
    int getNumber() const { return number; }
    RoomType getType() const { return type; }
    double getPrice() const { return price; }
    bool isOccupied() const { return occupied; }
    std::string getGuestName() const { return guestName; }
    int getOccupiedUntil() const { return occupiedUntil; }
    int getCheckInDay() const { return checkInDay; }
    
    // Виртуальные методы
    virtual bool occupy(const std::string& name, int days, int currentDay);
    virtual void freeRoom();
    virtual double calculateCost(int days) const;
    virtual std::string getTypeString() const;
};

#endif