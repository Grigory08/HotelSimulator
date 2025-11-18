#include <iostream>
#include <cstdlib>
#include <ctime>
#include <thread>
#include <chrono>
#include "../include/services/ApiServer.h"

int main() {
    std::srand(static_cast<unsigned int>(std::time(0)));
    
    std::cout << "=========================================" << std::endl;
    std::cout << "=== HOTEL SYSTEM ===" << std::endl;
    std::cout << "=========================================" << std::endl;
    std::cout << "Hotel configuration will be set via API" << std::endl;
    
    try {
        ApiServer server(8080);
        
        std::cout << "\n  Start server from:" << std::endl;
        std::cout << "   http://localhost:8080" << std::endl;
        std::cout << "\n  Valid API endpoints:" << std::endl;
        std::cout << "   GET  /api/hotel/status     - Check hotel status" << std::endl;
        std::cout << "   POST /api/hotel/initialize - Initialize hotel" << std::endl;
        std::cout << "   GET  /api/rooms            - All rooms" << std::endl;
        std::cout << "   GET  /api/rooms/available  - Free rooms" << std::endl;
        std::cout << "   POST /api/book             - Book rooms" << std::endl;
        std::cout << "   POST /api/simulate/day     - Simulate day" << std::endl;
        std::cout << "   GET  /api/status           - System status" << std::endl;
        std::cout << "   GET  /api/admin/statistics - Admin statistics" << std::endl;
        std::cout << "   POST /api/admin/checkout   - Checkout guest" << std::endl;
        
        std::cout << "\n  Press Ctrl+C to stop server" << std::endl;
        
        std::thread server_thread([&server]() {
            server.run();
        });
        
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        
        server_thread.join();
        
    } catch (const std::exception& e) {
        std::cerr << "  Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}