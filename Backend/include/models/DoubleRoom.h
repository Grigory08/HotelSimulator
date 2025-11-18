#ifndef DOUBLEROOM_H
#define DOUBLEROOM_H

#include "Room.h"

class DoubleRoom : public Room {
public:
    DoubleRoom(int roomNum) : Room(roomNum, RoomType::DOUBLE, 90.0) {}
    DoubleRoom(int roomNum, double price) : Room(roomNum, RoomType::DOUBLE, price) {}
    
    std::string getTypeString() const override {
        return "Double";
    }
};

#endif