#include <iostream>
#include <memory>
#include <map>
#include <random>
#include <ctime>
#include <iomanip>
#include "../../include/models/Room.h"

Room::Room(int num, RoomType t, double p) 
    : number(num), type(t), price(p), occupied(false), occupiedUntil(0) {}

Room::Room(int num, RoomType t) 
    : number(num), type(t), occupied(false), occupiedUntil(0) {
    switch(t) {
        case RoomType::LUX: price = 5000.0; break;
        case RoomType::DOUBLE: price = 3000.0; break;
        case RoomType::SINGLE: price = 2000.0; break;
        case RoomType::DOUBLE_SOFA: price = 4000.0; break;
        default: price = 0.0;
    }
}

bool Room::occupy(const std::string& name, int days, int currentDay) {
    if (occupied && occupiedUntil >= currentDay) {
        return false;
    }
    guestName = name;
    occupied = true;
    occupiedUntil = currentDay + days;
    checkInDay = currentDay;

    if (occupiedUntil <= currentDay) {
        occupiedUntil = currentDay + 1; // Минимум 1 день
    }
    return true;
}

void Room::freeRoom() {
    occupied = false;
    guestName = "";
    occupiedUntil = 0;
    checkInDay = 1;
}

void Room::setPrice(double newPrice) {
    price = newPrice;
}

double Room::calculateCost(int days) const {
    return price * days;
}

std::string Room::getTypeString() const {
    switch(type) {
        case RoomType::LUX: return "Lux";
        case RoomType::SEMI_LUX: return "Half lux"; 
        case RoomType::SINGLE: return "Single";
        case RoomType::DOUBLE: return "Double";
        case RoomType::DOUBLE_SOFA: return "Double sofa";
        default: return "Noname";
    }
}