import React, { useState, useEffect } from 'react';
import './HotelBooking.css';

const HotelBooking = () => {
    const [rooms, setRooms] = useState([]);
    const [loading, setLoading] = useState(true);
    const [selectedRoom, setSelectedRoom] = useState(null);
    const [bookingForm, setBookingForm] = useState({
        guestName: '',
        days: 1
    });
    const [message, setMessage] = useState('');
    const [currentDay, setCurrentDay] = useState(1);

    const API_BASE = 'http://localhost:8080/api';

    // Загрузка доступных комнат
    const loadAvailableRooms = async () => {
        try {
            setLoading(true);
            const response = await fetch(`${API_BASE}/rooms/available`);
            const data = await response.json();
            
            console.log('API Response:', data); // Для отладки
            
            if (data.success) {
                // Обрабатываем разные форматы данных
                let roomsArray = [];
                
                if (Array.isArray(data.rooms)) {
                    // Если rooms уже массив
                    roomsArray = data.rooms;
                } else if (typeof data.rooms === 'string') {
                    // Если rooms это JSON строка
                    try {
                        roomsArray = JSON.parse(data.rooms);
                    } catch (parseError) {
                        console.error('Error parsing rooms JSON:', parseError);
                        roomsArray = [];
                    }
                } else if (data.rooms && typeof data.rooms === 'object') {
                    // Если rooms это объект
                    roomsArray = Object.values(data.rooms);
                }
                
                // Убедимся, что это массив
                if (!Array.isArray(roomsArray)) {
                    roomsArray = [];
                }
                
                setRooms(roomsArray);
            } else {
                setMessage('Ошибка загрузки комнат: ' + (data.error || 'Неизвестная ошибка'));
                setRooms([]);
            }
        } catch (error) {
            setMessage('Ошибка подключения к серверу');
            console.error('Error loading rooms:', error);
            setRooms([]);
        } finally {
            setLoading(false);
        }
    };

    // Бронирование комнаты
    const bookRoom = async (roomNumber) => {
        if (!bookingForm.guestName.trim()) {
            setMessage('Введите имя гостя');
            return;
        }

        if (bookingForm.days < 1) {
            setMessage('Количество дней должно быть больше 0');
            return;
        }

        try {
            const response = await fetch(`${API_BASE}/book`, {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/json',
                },
                body: JSON.stringify({
                    roomNumber: roomNumber,
                    guestName: bookingForm.guestName,
                    days: bookingForm.days
                })
            });

            const data = await response.json();
            console.log('Booking response:', data); // Для отладки

            if (data.success) {
                setMessage(`✅ ${data.message} Стоимость: ${data.cost} у.е.`);
                setSelectedRoom(null);
                setBookingForm({ guestName: '', days: 1 });
                loadAvailableRooms(); // Обновляем список комнат
            } else {
                setMessage(`❌ ${data.error || 'Ошибка бронирования'}`);
            }
        } catch (error) {
            setMessage('Ошибка бронирования');
            console.error('Error booking room:', error);
        }
    };

    // Симуляция дня
    const simulateDay = async () => {
        try {
            const response = await fetch(`${API_BASE}/simulate/day`, {
                method: 'POST'
            });
            const data = await response.json();
            
            if (data.success) {
                setCurrentDay(data.currentDay);
                setMessage(`📅 День ${data.currentDay} симулирован`);
                loadAvailableRooms(); // Обновляем список после симуляции
            }
        } catch (error) {
            setMessage('Ошибка симуляции');
            console.error('Error simulating day:', error);
        }
    };

    // Получение статуса системы
    const getStatus = async () => {
        try {
            const response = await fetch(`${API_BASE}/status`);
            const data = await response.json();
            console.log('Status response:', data); // Для отладки
            
            if (data.success) {
                if (typeof data.status === 'string') {
                    try {
                        const status = JSON.parse(data.status);
                        setCurrentDay(status.currentDay || 1);
                    } catch (e) {
                        setCurrentDay(1);
                    }
                } else if (data.status && data.status.currentDay) {
                    setCurrentDay(data.status.currentDay);
                }
            }
        } catch (error) {
            console.error('Error getting status:', error);
        }
    };

    useEffect(() => {
        loadAvailableRooms();
        getStatus();
    }, []);

    const getRoomTypeColor = (type) => {
        switch(type) {
            case 'Люкс': return '#ffd700';
            case 'Двухместный': return '#87ceeb';
            case 'Одноместный': return '#98fb98';
            case 'Двухместный с диваном': return '#ffb6c1';
            default: return '#e0e0e0';
        }
    };

    const getRoomTypeIcon = (type) => {
        switch(type) {
            case 'Люкс': return '⭐';
            case 'Двухместный': return '🛌🛌';
            case 'Одноместный': return '🛌';
            case 'Двухместный с диваном': return '🛌🛋️';
            default: return '🏨';
        }
    };

    // Добавим проверку перед рендерингом
    const renderRooms = () => {
        if (!Array.isArray(rooms)) {
            return <div className="no-rooms">Ошибка: данные комнат в неверном формате</div>;
        }

        if (rooms.length === 0) {
            return <div className="no-rooms">😔 На данный момент нет свободных комнат</div>;
        }

        return (
            <div className="rooms-grid">
                {rooms.map(room => (
                    <div 
                        key={room.number} 
                        className="room-card"
                        style={{ borderColor: getRoomTypeColor(room.type) }}
                    >
                        <div 
                            className="room-header"
                            style={{ backgroundColor: getRoomTypeColor(room.type) }}
                        >
                            <span className="room-icon">{getRoomTypeIcon(room.type)}</span>
                            <h3>Комната №{room.number}</h3>
                        </div>
                        
                        <div className="room-body">
                            <p className="room-type">{room.type}</p>
                            <p className="room-price">{room.price} у.е./день</p>
                            <p className="room-status">
                                {room.occupied ? '❌ Занята' : '✅ Свободна'}
                            </p>
                        </div>
                        
                        <div className="room-actions">
                            <button 
                                onClick={() => setSelectedRoom(room)}
                                disabled={room.occupied}
                                className={`book-btn ${room.occupied ? 'disabled' : ''}`}
                            >
                                {room.occupied ? 'Занята' : '🛎️ Забронировать'}
                            </button>
                        </div>
                    </div>
                ))}
            </div>
        );
    };

    return (
        <div className="hotel-booking">
            {/* Заголовок */}
            <header className="booking-header">
                <h1>🏨 Гостиница "Комфорт"</h1>
                <p>Система онлайн-бронирования номеров</p>
                <div className="status-bar">
                    <span>Текущий день: {currentDay}</span>
                    <button onClick={simulateDay} className="simulate-btn">
                        ⏭️ Симулировать день
                    </button>
                </div>
            </header>

            {/* Сообщения */}
            {message && (
                <div className={`message ${message.includes('✅') ? 'success' : 'error'}`}>
                    {message}
                </div>
            )}

            {/* Форма бронирования */}
            {selectedRoom && (
                <div className="booking-modal">
                    <div className="modal-content">
                        <h3>Бронирование комнаты №{selectedRoom.number}</h3>
                        <div className="room-info">
                            <p><strong>Тип:</strong> {selectedRoom.type}</p>
                            <p><strong>Цена за день:</strong> {selectedRoom.price} у.е.</p>
                            <p><strong>Стоимость за {bookingForm.days} дней:</strong> {selectedRoom.price * bookingForm.days} у.е.</p>
                        </div>
                        
                        <div className="booking-form">
                            <input
                                type="text"
                                placeholder="Введите имя гостя"
                                value={bookingForm.guestName}
                                onChange={(e) => setBookingForm({...bookingForm, guestName: e.target.value})}
                                className="form-input"
                            />
                            <div className="days-selector">
                                <label>Количество дней:</label>
                                <input
                                    type="number"
                                    min="1"
                                    max="30"
                                    value={bookingForm.days}
                                    onChange={(e) => setBookingForm({...bookingForm, days: parseInt(e.target.value) || 1})}
                                    className="form-input"
                                />
                            </div>
                        </div>
                        
                        <div className="modal-actions">
                            <button 
                                onClick={() => bookRoom(selectedRoom.number)}
                                className="confirm-btn"
                            >
                                ✅ Подтвердить бронирование
                            </button>
                            <button 
                                onClick={() => setSelectedRoom(null)}
                                className="cancel-btn"
                            >
                                ❌ Отмена
                            </button>
                        </div>
                    </div>
                </div>
            )}

            {/* Список комнат */}
            <div className="rooms-section">
                <h2>Доступные номера</h2>
                
                {loading ? (
                    <div className="loading">Загрузка комнат...</div>
                ) : (
                    renderRooms()
                )}
            </div>

            {/* Легенда */}
            <div className="legend">
                <h4>Типы номеров:</h4>
                <div className="legend-items">
                    <div className="legend-item">
                        <span className="color-dot" style={{backgroundColor: '#ffd700'}}></span>
                        <span>Люкс</span>
                    </div>
                    <div className="legend-item">
                        <span className="color-dot" style={{backgroundColor: '#87ceeb'}}></span>
                        <span>Двухместный</span>
                    </div>
                    <div className="legend-item">
                        <span className="color-dot" style={{backgroundColor: '#98fb98'}}></span>
                        <span>Одноместный</span>
                    </div>
                    <div className="legend-item">
                        <span className="color-dot" style={{backgroundColor: '#ffb6c1'}}></span>
                        <span>Двухместный с диваном</span>
                    </div>
                </div>
            </div>
        </div>
    );
};

export default HotelBooking;