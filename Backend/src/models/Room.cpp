#include <iostream>
#include <memory>
#include <map>
#include <random>
#include <ctime>
#include <iomanip>
#include "../../include/models/Room.h"

Room::Room(int num, RoomType t, double p) 
    : number(num), type(t), price(p), occupied(false), occupiedUntil(0) {}

bool Room::occupy(const std::string& name, int days, int currentDay) {
    if (occupied && occupiedUntil >= currentDay) {
        return false;
    }
    guestName = name;
    occupied = true;
    occupiedUntil = currentDay + days;
    return true;
}

void Room::freeRoom() {
    occupied = false;
    guestName = "";
    occupiedUntil = 0;
}

double Room::calculateCost(int days) const {
    return price * days;
}

std::string Room::getTypeString() const {
    switch(type) {
        case RoomType::LUX: return "Люкс";
        case RoomType::SEMI_LUX: return "Полулюкс";
        case RoomType::SINGLE: return "Одноместный";
        case RoomType::DOUBLE: return "Двухместный";
        case RoomType::DOUBLE_SOFA: return "Двухместный с диваном";
        default: return "Неизвестный";
    }
}