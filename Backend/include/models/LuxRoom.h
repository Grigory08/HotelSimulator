#ifndef LUXROOM_H
#define LUXROOM_H

#include "Room.h"

class LuxRoom : public Room {
public:
    LuxRoom(int roomNum) : Room(roomNum, RoomType::LUX, 120.0) {}
    LuxRoom(int roomNum, double price) : Room(roomNum, RoomType::LUX, price) {}
    
    std::string getTypeString() const override {
        return "Lux";
    }
};

#endif