import React, { useState, useEffect } from 'react';
import './HotelBooking.css';

const AdminPanel = () => {
    const [statistics, setStatistics] = useState(null);
    const [loading, setLoading] = useState(true);
    const [message, setMessage] = useState('');
    const [activeTab, setActiveTab] = useState('overview');

    const API_BASE = 'http://localhost:8080/api';

    // Загрузка статистики
    const loadStatistics = async () => {
        try {
            setLoading(true);
            const response = await fetch(`${API_BASE}/admin/statistics`);
            const data = await response.json();
            
            if (data.success) {
                setStatistics(data.statistics);
            } else {
                setMessage('Ошибка загрузки статистики: ' + (data.error || 'Неизвестная ошибка'));
            }
        } catch (error) {
            setMessage('Ошибка подключения к серверу');
            console.error('Error loading statistics:', error);
        } finally {
            setLoading(false);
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
                setMessage(`📅 День ${data.currentDay} успешно симулирован`);
                loadStatistics();
            }
        } catch (error) {
            setMessage('Ошибка симуляции');
            console.error('Error simulating day:', error);
        }
    };

    // Выселение гостя
    const checkOutGuest = async (roomNumber) => {
        try {
            const response = await fetch(`${API_BASE}/admin/checkout`, {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/json',
                },
                body: JSON.stringify({
                    roomNumber: roomNumber
                })
            });

            const data = await response.json();
            
            if (data.success) {
                setMessage(`✅ ${data.message}`);
                loadStatistics();
            } else {
                setMessage(`❌ ${data.error || 'Ошибка выселения'}`);
            }
        } catch (error) {
            setMessage('Ошибка выселения');
            console.error('Error checking out:', error);
        }
    };

    useEffect(() => {
        loadStatistics();
    }, []);

    // Форматирование чисел
    const formatNumber = (num) => {
        return new Intl.NumberFormat('ru-RU').format(num);
    };

    // Форматирование процентов
    const formatPercent = (num) => {
        return `${num}%`;
    };

    // Форматирование денег
    const formatMoney = (num) => {
        return `${formatNumber(num)} ₽`;
    };

    // Рендер общей статистики
    const renderOverview = () => {
        if (!statistics) return null;

        return (
            <div className="overview-grid">
                <div className="stat-card revenue">
                    <div className="stat-icon">💰</div>
                    <div className="stat-content">
                        <h3>Общая прибыль</h3>
                        <div className="stat-value">{formatMoney(statistics.totalRevenue)}</div>
                    </div>
                </div>

                <div className="stat-card occupancy">
                    <div className="stat-icon">🏨</div>
                    <div className="stat-content">
                        <h3>Заполненность</h3>
                        <div className="stat-value">{formatPercent(statistics.occupancyRate)}</div>
                        <div className="stat-subtext">
                            {statistics.occupiedRooms} / {statistics.totalRooms} номеров
                        </div>
                    </div>
                </div>

                <div className="stat-card available">
                    <div className="stat-icon">✅</div>
                    <div className="stat-content">
                        <h3>Свободные номера</h3>
                        <div className="stat-value">{statistics.availableRooms}</div>
                    </div>
                </div>

                <div className="stat-card day">
                    <div className="stat-icon">📅</div>
                    <div className="stat-content">
                        <h3>Текущий день</h3>
                        <div className="stat-value">{statistics.currentDay}</div>
                    </div>
                </div>
            </div>
        );
    };

    // Рендер статистики по типам номеров
    const renderRoomStats = () => {
        if (!statistics || !statistics.roomTypeStats) return null;

        const roomTypes = ['Lux', 'Double', 'Single', 'Dobule sofa'];

        return (
            <div className="room-stats">
                <h3>Статистика по типам номеров</h3>
                <div className="stats-table">
                    <div className="table-header">
                        <div>Тип номера</div>
                        <div>Всего</div>
                        <div>Занято</div>
                        <div>Свободно</div>
                        <div>Заполненность</div>
                        <div>Прибыль</div>
                    </div>
                    {roomTypes.map(type => {
                        const stats = statistics.roomTypeStats[type];
                        if (!stats) return null;
                        
                        const occupied = stats.occupied || 0;
                        const total = stats.total || 0;
                        const free = total - occupied;
                        const occupancyRate = total > 0 ? Math.round((occupied / total) * 100) : 0;
                        const revenue = stats.revenue || 0;

                        return (
                            <div key={type} className="table-row">
                                <div className="room-type-cell">
                                    <span className="type-badge">{type}</span>
                                </div>
                                <div>{total}</div>
                                <div className={occupied > 0 ? 'occupied' : ''}>{occupied}</div>
                                <div className={free > 0 ? 'available' : ''}>{free}</div>
                                <div>
                                    <div className="occupancy-bar">
                                        <div 
                                            className="occupancy-fill"
                                            style={{width: `${occupancyRate}%`}}
                                        ></div>
                                        <span className="occupancy-text">{occupancyRate}%</span>
                                    </div>
                                </div>
                                <div className="revenue-cell">{formatMoney(revenue)}</div>
                            </div>
                        );
                    })}
                </div>
            </div>
        );
    };

    // Рендер текущих бронирований
    const renderBookings = () => {
        if (!statistics || !statistics.currentBookings) return null;

        if (statistics.currentBookings.length === 0) {
            return <div className="no-bookings">Нет активных бронирований</div>;
        }

        return (
            <div className="bookings-list">
                <h3>Текущие бронирования ({statistics.currentBookings.length})</h3>
                <div className="bookings-grid">
                    {statistics.currentBookings.map(booking => (
                        <div key={booking.roomNumber} className="booking-card">
                            <div className="booking-header">
                                <h4>Номер {booking.roomNumber}</h4>
                                <span className="room-type-badge">{booking.roomType}</span>
                            </div>
                            <div className="booking-details">
                                <div className="detail-item">
                                    <span className="label">Гость:</span>
                                    <span className="value">{booking.guestName}</span>
                                </div>
                                <div className="detail-item">
                                    <span className="label">Заезд:</span>
                                    <span className="value">День {booking.checkInDay}</span>
                                </div>
                                <div className="detail-item">
                                    <span className="label">Выезд:</span>
                                    <span className="value">День {booking.checkOutDay}</span>
                                </div>
                                <div className="detail-item">
                                    <span className="label">Осталось дней:</span>
                                    <span className="value highlight">{booking.remainingDays}</span>
                                </div>
                                <div className="detail-item">
                                    <span className="label">Стоимость:</span>
                                    <span className="value">{formatMoney(booking.pricePerDay)}/день</span>
                                </div>
                                <div className="detail-item total">
                                    <span className="label">Общая стоимость:</span>
                                    <span className="value">{formatMoney(booking.totalRevenue)}</span>
                                </div>
                            </div>
                            <div className="booking-actions">
                                <button 
                                    onClick={() => checkOutGuest(booking.roomNumber)}
                                    className="checkout-btn"
                                >
                                    Выселить
                                </button>
                            </div>
                        </div>
                    ))}
                </div>
            </div>
        );
    };

    return (
        <div className="admin-panel">
            {/* Заголовок */}
            <header className="admin-header">
                <div className="header-content">
                    <h1>🏨 Панель управления отелем</h1>
                    <p>Административная панель управления и мониторинга</p>
                    <div className="header-actions">
                        <button onClick={simulateDay} className="simulate-day-btn">
                            ⏭️ Симулировать следующий день
                        </button>
                        <button onClick={loadStatistics} className="refresh-btn">
                            🔄 Обновить
                        </button>
                    </div>
                </div>
            </header>

            {/* Сообщения */}
            {message && (
                <div className={`message ${message.includes('✅') ? 'success' : 'error'}`}>
                    {message}
                </div>
            )}

            {/* Навигация */}
            <nav className="admin-nav">
                <div className="container">
                    <div className="nav-tabs">
                        <button 
                            className={`tab ${activeTab === 'overview' ? 'active' : ''}`}
                            onClick={() => setActiveTab('overview')}
                        >
                            📊 Обзор
                        </button>
                        <button 
                            className={`tab ${activeTab === 'rooms' ? 'active' : ''}`}
                            onClick={() => setActiveTab('rooms')}
                        >
                            🏠 Номера
                        </button>
                        <button 
                            className={`tab ${activeTab === 'bookings' ? 'active' : ''}`}
                            onClick={() => setActiveTab('bookings')}
                        >
                            📋 Бронирования
                        </button>
                    </div>
                </div>
            </nav>

            {/* Основной контент */}
            <div className="admin-content">
                <div className="container">
                    {loading ? (
                        <div className="loading">
                            <div className="spinner"></div>
                            <p>Загрузка статистики...</p>
                        </div>
                    ) : (
                        <>
                            {activeTab === 'overview' && renderOverview()}
                            {activeTab === 'rooms' && renderRoomStats()}
                            {activeTab === 'bookings' && renderBookings()}
                        </>
                    )}
                </div>
            </div>

            {/* Футер с информацией */}
            {statistics && (
                <footer className="admin-footer">
                    <div className="container">
                        <div className="footer-info">
                            <span>Общее количество номеров: {statistics.totalRooms}</span>
                            <span>•</span>
                            <span>Занято: {statistics.occupiedRooms}</span>
                            <span>•</span>
                            <span>Свободно: {statistics.availableRooms}</span>
                            <span>•</span>
                            <span>Текущий день: {statistics.currentDay}</span>
                        </div>
                    </div>
                </footer>
            )}
        </div>
    );
};

export default AdminPanel;