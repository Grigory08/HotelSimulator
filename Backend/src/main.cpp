#include <iostream>
#include <cstdlib>
#include <ctime>
#include <thread>
#include <chrono>
#include "../include/services/ApiServer.h"
#include "../include/models/HotelSystem.h"

int main() {
    std::srand(static_cast<unsigned int>(std::time(0))); // Исправлено предупреждение
    
    const int TOTAL_ROOMS = 25;
    const int SIMULATION_DAYS = 30;
    
    std::cout << "=========================================" << std::endl;
    std::cout << "=== СИСТЕМА УПРАВЛЕНИЯ ГОСТИНИЦЕЙ ===" << std::endl;
    std::cout << "=========================================" << std::endl;
    std::cout << "Комнат: " << TOTAL_ROOMS << std::endl;
    std::cout << "Дней моделирования: " << SIMULATION_DAYS << std::endl;
    
    try {
        // Создаем систему гостиницы
        HotelSystem hotel(TOTAL_ROOMS, SIMULATION_DAYS);
        
        // Запускаем API сервер
        ApiServer server(8080, hotel);
        
        std::cout << "\n🚀 Сервер запущен! Фронтенд может подключаться к:" << std::endl;
        std::cout << "   http://localhost:8080" << std::endl;
        std::cout << "\n📡 Доступные API endpoints:" << std::endl;
        std::cout << "   GET  /api/rooms          - Все комнаты" << std::endl;
        std::cout << "   GET  /api/rooms/available - Свободные комнаты" << std::endl;
        std::cout << "   POST /api/book           - Бронирование" << std::endl;
        std::cout << "   POST /api/simulate/day   - Симуляция дня" << std::endl;
        std::cout << "   GET  /api/status         - Статус системы" << std::endl;
        
        std::cout << "\n💡 Нажмите Ctrl+C для остановки сервера" << std::endl;
        
        // Запускаем сервер в отдельном потоке
        std::thread server_thread([&server]() {
            server.run();
        });
        
        // Основной цикл можно использовать для дополнительной логики
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        
        server_thread.join();
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Ошибка: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}