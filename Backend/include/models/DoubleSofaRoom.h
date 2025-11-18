#ifndef DOUBLESOFAROOM_H
#define DOUBLESOFAROOM_H

#include "Room.h"

class DoubleSofaRoom : public Room {
private:
    bool singlePerson;

public:
    DoubleSofaRoom(int roomNum) : Room(roomNum, RoomType::DOUBLE_SOFA, 85.0), singlePerson(false) {}
    DoubleSofaRoom(int roomNum, double price) : Room(roomNum, RoomType::DOUBLE_SOFA, price), singlePerson(false) {}
    
    
    double calculateCost(int days) const override {
        return singlePerson ? price * days * 0.7 : price * days;
    }
    
    bool occupy(const std::string& name, int days, int currentDay) override {
        singlePerson = true; // Для упрощения всегда как одноместный
        return Room::occupy(name, days, currentDay);
    }
    
    std::string getTypeString() const override {
        return "Dobule sofa";
    }
};

#endif