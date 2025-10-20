#ifndef DOUBLEROOM_H
#define DOUBLEROOM_H

#include "Room.h"

class DoubleRoom : public Room {
public:
    DoubleRoom(int roomNum) : Room(roomNum, RoomType::DOUBLE, 90.0) {}
    
    std::string getTypeString() const override {
        return "Двухместный";
    }
};

#endif