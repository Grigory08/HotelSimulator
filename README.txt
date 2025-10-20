# Полная очистка и пересборка (рекомендуется)
rmdir /s /q build
mkdir build
cd build
cmake ..
cmake --build . --config Debug

# Запуск сервера
build\Debug\hotel-backend.exe