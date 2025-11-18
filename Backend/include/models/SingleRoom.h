#ifndef SINGLEROOM_H
#define SINGLEROOM_H

#include "Room.h"

class SingleRoom : public Room {
public:
    SingleRoom(int roomNum) : Room(roomNum, RoomType::SINGLE, 70.0) {}
    SingleRoom(int roomNum, double price) : Room(roomNum, RoomType::SINGLE, price) {}

    
    double calculateCost(int days) const override {
        return price * days;
    }
    
    std::string getTypeString() const override {
        return "Single";
    }
};

#endif