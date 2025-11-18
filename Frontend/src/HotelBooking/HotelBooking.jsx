import React, { useState, useEffect } from 'react';
import './HotelBooking.css';

const AdminPanel = () => {
    const [statistics, setStatistics] = useState(null);
    const [loading, setLoading] = useState(true);
    const [message, setMessage] = useState('');
    const [activeTab, setActiveTab] = useState('overview');
    const [hotelInitialized, setHotelInitialized] = useState(false);
    const [showHotelForm, setShowHotelForm] = useState(false);
    const [hotelConfig, setHotelConfig] = useState({
        luxRooms: 5,
        doubleRooms: 10,
        singleRooms: 15,
        sofaRooms: 8,
        luxPrice: 5000,
        doublePrice: 3000,
        singlePrice: 2000,
        sofaPrice: 4000,
        luxFrequency: 20,
        doubleFrequency: 30,
        singleFrequency: 30,
        sofaFrequency: 20
    });

    const API_BASE = 'http://localhost:8080/api';

    const checkHotelStatus = async () => {
        try {
            const response = await fetch(`${API_BASE}/hotel/status`);
            const data = await response.json();
            
            if (data.success) {
                setHotelInitialized(data.initialized);
                if (data.initialized) {
                    loadStatistics();
                    // Загружаем текущие настройки при проверке статуса
                    loadCurrentConfig();
                } else {
                    setShowHotelForm(true);
                }
            }
        } catch (error) {
            console.error('Error checking hotel status:', error);
        }
    };

    // Новая функция для загрузки текущих настроек
    const loadCurrentConfig = async () => {
        try {
            const response = await fetch(`${API_BASE}/hotel/current-config`);
            const data = await response.json();
            
            if (data.success && data.config) {
                setHotelConfig(prev => ({
                    ...prev,
                    luxPrice: data.config.prices?.lux || prev.luxPrice,
                    doublePrice: data.config.prices?.double || prev.doublePrice,
                    singlePrice: data.config.prices?.single || prev.singlePrice,
                    sofaPrice: data.config.prices?.sofa || prev.sofaPrice,
                    luxFrequency: data.config.frequencies?.lux || prev.luxFrequency,
                    doubleFrequency: data.config.frequencies?.double || prev.doubleFrequency,
                    singleFrequency: data.config.frequencies?.single || prev.singleFrequency,
                    sofaFrequency: data.config.frequencies?.sofa || prev.sofaFrequency
                }));
            }
        } catch (error) {
            console.error('Error loading current config:', error);
        }
    };

    const initializeHotel = async () => {
        try {
            setLoading(true);
            const response = await fetch(`${API_BASE}/hotel/initialize`, {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/json',
                },
                body: JSON.stringify(hotelConfig)
            });

            const data = await response.json();
            
            if (data.success) {
                setHotelInitialized(true);
                setShowHotelForm(false);
                setMessage('✅ Отель успешно инициализирован!');
                loadStatistics();
            } else {
                setMessage(`❌ ${data.error || 'Ошибка инициализации отеля'}`);
            }
        } catch (error) {
            setMessage('Ошибка подключения к серверу');
            console.error('Error initializing hotel:', error);
        } finally {
            setLoading(false);
        }
    };

    const updateHotelConfig = async () => {
        try {
            setLoading(true);
            const response = await fetch(`${API_BASE}/hotel/update-config`, {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/json',
                },
                body: JSON.stringify({
                    prices: {
                        lux: hotelConfig.luxPrice,
                        double: hotelConfig.doublePrice,
                        single: hotelConfig.singlePrice,
                        sofa: hotelConfig.sofaPrice
                    },
                    frequencies: {
                        lux: hotelConfig.luxFrequency,
                        double: hotelConfig.doubleFrequency,
                        single: hotelConfig.singleFrequency,
                        sofa: hotelConfig.sofaFrequency
                    }
                })
            });

            const data = await response.json();
            
            if (data.success) {
                setMessage('✅ Настройки отеля успешно обновлены!');
                setShowHotelForm(false);
                loadStatistics();
            } else {
                setMessage(`❌ ${data.error || 'Ошибка обновления настроек'}`);
            }
        } catch (error) {
            setMessage('Ошибка подключения к серверу');
            console.error('Error updating hotel config:', error);
        } finally {
            setLoading(false);
        }
    };

    const resetSimulation = async () => {
        if (!window.confirm('Вы уверены, что хотите сбросить симуляцию? Все данные будут потеряны.')) {
            return;
        }

        try {
            setLoading(true);
            const response = await fetch(`${API_BASE}/hotel/reset`, {
                method: 'POST'
            });

            const data = await response.json();
            
            if (data.success) {
                setMessage('✅ Симуляция сброшена!');
                setStatistics(null);
                setHotelInitialized(false);
                setShowHotelForm(true);
            } else {
                setMessage(`❌ ${data.error || 'Ошибка сброса симуляции'}`);
            }
        } catch (error) {
            setMessage('Ошибка подключения к серверу');
            console.error('Error resetting simulation:', error);
        } finally {
            setLoading(false);
        }
    };

    const loadStatistics = async () => {
        if (!hotelInitialized) return;
        
        try {
            setLoading(true);
            const response = await fetch(`${API_BASE}/admin/statistics`);
            const data = await response.json();
            
            if (data.success) {
                setStatistics(data.statistics);
            } else if (data.code === 'HOTEL_NOT_INITIALIZED') {
                setHotelInitialized(false);
                setShowHotelForm(true);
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
        checkHotelStatus();
    }, []);

    const renderHotelSetupForm = () => {
        const totalRooms = hotelConfig.luxRooms + hotelConfig.doubleRooms + hotelConfig.singleRooms + hotelConfig.sofaRooms;
        const totalFrequency = hotelConfig.luxFrequency + hotelConfig.doubleFrequency + hotelConfig.singleFrequency + hotelConfig.sofaFrequency;

        const isInitialSetup = !hotelInitialized;

        return (
            <div className="hotel-setup-overlay">
                <div className="hotel-setup-form">
                    <div className="setup-header">
                        <h2>{isInitialSetup ? '🏨 Настройка отеля' : '⚙️ Обновление настроек отеля'}</h2>
                        <p>
                            {isInitialSetup 
                                ? 'Укажите количество номеров, цены и частоты бронирования' 
                                : 'Обновите цены и частоты бронирования. Текущая симуляция сохранится.'}
                        </p>
                        {!isInitialSetup && (
                            <div className="setup-warning">
                                ⚠️ Изменение количества комнат потребует сброса симуляции
                            </div>
                        )}
                    </div>
                    
                    <div className="room-config-grid">
                        {/* Lux Room Config */}
                        <div className="room-config-card lux">
                            <div className="room-type-header">
                                <span className="room-icon">⭐</span>
                                <h3>Люкс</h3>
                            </div>
                            <p className="room-description">Премиальные номера с повышенным комфортом</p>
                            
                            <div className="config-section">
                                <label>Количество номеров:</label>
                                <div className="room-counter">
                                    <button 
                                        onClick={() => setHotelConfig(prev => ({...prev, luxRooms: Math.max(0, prev.luxRooms - 1)}))}
                                        className="counter-btn"
                                        disabled={!isInitialSetup}
                                    >
                                        -
                                    </button>
                                    <span className="room-count">{hotelConfig.luxRooms}</span>
                                    <button 
                                        onClick={() => setHotelConfig(prev => ({...prev, luxRooms: prev.luxRooms + 1}))}
                                        className="counter-btn"
                                        disabled={!isInitialSetup}
                                    >
                                        +
                                    </button>
                                </div>
                                {!isInitialSetup && (
                                    <div className="config-note">Только при начальной настройке</div>
                                )}
                            </div>

                            <div className="config-section">
                                <label>Цена за сутки (₽):</label>
                                <input
                                    type="number"
                                    value={hotelConfig.luxPrice}
                                    onChange={(e) => setHotelConfig(prev => ({...prev, luxPrice: parseInt(e.target.value) || 0}))}
                                    min="1000"
                                    step="100"
                                    className="price-input-field"
                                />
                            </div>

                            <div className="config-section">
                                <label>Частота бронирования (%):</label>
                                <div className="frequency-control">
                                    <input
                                        type="number"
                                        min="0"
                                        max="100"
                                        value={hotelConfig.luxFrequency}
                                        onChange={(e) => {
                                            const value = parseInt(e.target.value) || 0;
                                            setHotelConfig(prev => ({...prev, luxFrequency: Math.min(100, Math.max(0, value))}));
                                        }}
                                        className="frequency-input"
                                    />
                                    <span className="frequency-value">%</span>
                                </div>
                            </div>
                        </div>

                        {/* Double Room Config */}
                        <div className="room-config-card double">
                            <div className="room-type-header">
                                <span className="room-icon">👥</span>
                                <h3>Двухместный</h3>
                            </div>
                            <p className="room-description">Стандартные номера для двух гостей</p>
                            
                            <div className="config-section">
                                <label>Количество номеров:</label>
                                <div className="room-counter">
                                    <button 
                                        onClick={() => setHotelConfig(prev => ({...prev, doubleRooms: Math.max(0, prev.doubleRooms - 1)}))}
                                        className="counter-btn"
                                        disabled={!isInitialSetup}
                                    >
                                        -
                                    </button>
                                    <span className="room-count">{hotelConfig.doubleRooms}</span>
                                    <button 
                                        onClick={() => setHotelConfig(prev => ({...prev, doubleRooms: prev.doubleRooms + 1}))}
                                        className="counter-btn"
                                        disabled={!isInitialSetup}
                                    >
                                        +
                                    </button>
                                </div>
                                {!isInitialSetup && (
                                    <div className="config-note">Только при начальной настройке</div>
                                )}
                            </div>

                            <div className="config-section">
                                <label>Цена за сутки (₽):</label>
                                <input
                                    type="number"
                                    value={hotelConfig.doublePrice}
                                    onChange={(e) => setHotelConfig(prev => ({...prev, doublePrice: parseInt(e.target.value) || 0}))}
                                    min="1000"
                                    step="100"
                                    className="price-input-field"
                                />
                            </div>

                            <div className="config-section">
                                <label>Частота бронирования (%):</label>
                                <div className="frequency-control">
                                    <input
                                        type="number"
                                        min="0"
                                        max="100"
                                        value={hotelConfig.doubleFrequency}
                                        onChange={(e) => {
                                            const value = parseInt(e.target.value) || 0;
                                            setHotelConfig(prev => ({...prev, doubleFrequency: Math.min(100, Math.max(0, value))}));
                                        }}
                                        className="frequency-input"
                                    />
                                    <span className="frequency-value">{hotelConfig.doubleFrequency}%</span>
                                </div>
                            </div>
                        </div>

                        {/* Single Room Config */}
                        <div className="room-config-card single">
                            <div className="room-type-header">
                                <span className="room-icon">👤</span>
                                <h3>Одноместный</h3>
                            </div>
                            <p className="room-description">Экономные номера для одного гостя</p>
                            
                            <div className="config-section">
                                <label>Количество номеров:</label>
                                <div className="room-counter">
                                    <button 
                                        onClick={() => setHotelConfig(prev => ({...prev, singleRooms: Math.max(0, prev.singleRooms - 1)}))}
                                        className="counter-btn"
                                        disabled={!isInitialSetup}
                                    >
                                        -
                                    </button>
                                    <span className="room-count">{hotelConfig.singleRooms}</span>
                                    <button 
                                        onClick={() => setHotelConfig(prev => ({...prev, singleRooms: prev.singleRooms + 1}))}
                                        className="counter-btn"
                                        disabled={!isInitialSetup}
                                    >
                                        +
                                    </button>
                                </div>
                                {!isInitialSetup && (
                                    <div className="config-note">Только при начальной настройке</div>
                                )}
                            </div>

                            <div className="config-section">
                                <label>Цена за сутки (₽):</label>
                                <input
                                    type="number"
                                    value={hotelConfig.singlePrice}
                                    onChange={(e) => setHotelConfig(prev => ({...prev, singlePrice: parseInt(e.target.value) || 0}))}
                                    min="1000"
                                    step="100"
                                    className="price-input-field"
                                />
                            </div>

                            <div className="config-section">
                                <label>Частота бронирования (%):</label>
                                <div className="frequency-control">
                                    <input
                                        type="number"
                                        min="0"
                                        max="100"
                                        value={hotelConfig.singleFrequency}
                                        onChange={(e) => {
                                            const value = parseInt(e.target.value) || 0;
                                            setHotelConfig(prev => ({...prev, singleFrequency: Math.min(100, Math.max(0, value))}));
                                        }}
                                        className="frequency-input"
                                    />
                                    <span className="frequency-value">{hotelConfig.singleFrequency}%</span>
                                </div>
                            </div>
                        </div>

                        {/* Sofa Room Config */}
                        <div className="room-config-card sofa">
                            <div className="room-type-header">
                                <span className="room-icon">👨‍👩‍👧‍👦</span>
                                <h3>Семейный</h3>
                            </div>
                            <p className="room-description">Просторные номера для семей</p>
                            
                            <div className="config-section">
                                <label>Количество номеров:</label>
                                <div className="room-counter">
                                    <button 
                                        onClick={() => setHotelConfig(prev => ({...prev, sofaRooms: Math.max(0, prev.sofaRooms - 1)}))}
                                        className="counter-btn"
                                        disabled={!isInitialSetup}
                                    >
                                        -
                                    </button>
                                    <span className="room-count">{hotelConfig.sofaRooms}</span>
                                    <button 
                                        onClick={() => setHotelConfig(prev => ({...prev, sofaRooms: prev.sofaRooms + 1}))}
                                        className="counter-btn"
                                        disabled={!isInitialSetup}
                                    >
                                        +
                                    </button>
                                </div>
                                {!isInitialSetup && (
                                    <div className="config-note">Только при начальной настройке</div>
                                )}
                            </div>

                            <div className="config-section">
                                <label>Цена за сутки (₽):</label>
                                <input
                                    type="number"
                                    value={hotelConfig.sofaPrice}
                                    onChange={(e) => setHotelConfig(prev => ({...prev, sofaPrice: parseInt(e.target.value) || 0}))}
                                    min="1000"
                                    step="100"
                                    className="price-input-field"
                                />
                            </div>

                            <div className="config-section">
                                <label>Частота бронирования (%):</label>
                                <div className="frequency-control">
                                    <input
                                        type="input"
                                        min="0"
                                        max="100"
                                        value={hotelConfig.sofaFrequency}
                                        onChange={(e) => {
                                            const value = parseInt(e.target.value) || 0;
                                            setHotelConfig(prev => ({...prev, sofaFrequency: Math.min(100, Math.max(0, value))}));
                                        }}
                                        className="frequency-input"
                                    />
                                    <span className="frequency-value">{hotelConfig.sofaFrequency}%</span>
                                </div>
                            </div>
                        </div>
                    </div>

                    <div className="setup-summary">
                        <div className="summary-stats">
                            <div className="stat-item">
                                <strong>Всего номеров: {totalRooms}</strong>
                            </div>
                            <div className="stat-item">
                                <strong>Общая частота: {totalFrequency}%</strong>
                                {totalFrequency !== 100 && (
                                    <span className="warning">⚠️ Сумма частот должна быть 100%</span>
                                )}
                            </div>
                        </div>
                        <div className="setup-actions">
                            {isInitialSetup ? (
                                <button 
                                    onClick={initializeHotel}
                                    disabled={totalRooms === 0 || totalFrequency !== 100}
                                    className="start-simulation-btn"
                                >
                                    🚀 Начать симуляцию
                                </button>
                            ) : (
                                <div className="update-actions">
                                    <button 
                                        onClick={updateHotelConfig}
                                        disabled={totalFrequency !== 100}
                                        className="update-config-btn"
                                    >
                                        💾 Сохранить настройки
                                    </button>
                                    <button 
                                        onClick={() => setShowHotelForm(false)}
                                        className="cancel-btn"
                                    >
                                        ❌ Отмена
                                    </button>
                                </div>
                            )}
                        </div>
                    </div>
                </div>
            </div>
        );
    };
    // Форматирование чисел
    const formatNumber = (num) => {
        return new Intl.NumberFormat('ru-RU').format(num || 0);
    };

    const formatPercent = (num) => {
        return `${Math.round(num || 0)}%`;
    };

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
                        <div className="stat-subtext">Накопленная за все дни</div>
                    </div>
                </div>

                <div className="stat-card day">
                    <div className="stat-icon">📅</div>
                    <div className="stat-content">
                        <h3>Текущий день</h3>
                        <div className="stat-value">{statistics.currentDay}</div>
                    </div>
                </div>

                <div className="stat-card total-requests">
                    <div className="stat-icon">📋</div>
                    <div className="stat-content">
                        <h3>Всего запросов</h3>
                        <div className="stat-value">{statistics.totalRequests || 0}</div>
                    </div>
                </div>

                <div className="stat-card successful-bookings">
                    <div className="stat-icon">✅</div>
                    <div className="stat-content">
                        <h3>Успешных броней</h3>
                        <div className="stat-value">{statistics.successfulBookings || 0}</div>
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
                <div className="stats-table-container">
                    <div className="stats-table">
                        <div className="table-header">
                            <div>Тип номера</div>
                            <div>Всего</div>
                            <div>Занято</div>
                            <div>Свободно</div>
                            <div>Заполненность</div>
                            <div>Прибыль</div>
                            <div>Частота</div>
                        </div>
                        {roomTypes.map(type => {
                            const stats = statistics.roomTypeStats[type];
                            if (!stats) return null;
                            
                            const occupied = stats.occupied || 0;
                            const total = stats.total || 0;
                            const free = total - occupied;
                            const occupancyRate = total > 0 ? Math.round((occupied / total) * 100) : 0;
                            const revenue = stats.revenue || 0;
                            const frequency = stats.frequency || 0;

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
                                    <div className="frequency-cell">{frequency}%</div>
                                </div>
                            );
                        })}
                    </div>
                </div>
            </div>
        );
    };

    // Рендер текущих бронирований
    const renderBookings = () => {
        if (!statistics) return null;

        const currentBookings = statistics.currentBookings || [];
        const totalRooms = statistics.totalRooms || 0;
        const occupiedRooms = statistics.occupiedRooms || 0;
        const availableRooms = totalRooms - occupiedRooms;

        return (
            <div className="bookings-list">
                <div className="bookings-header">
                    <h3>Текущие бронирования ({currentBookings.length})</h3>
                    <div className="rooms-summary">
                        <span>Всего номеров: {totalRooms}</span>
                        <span>Занято: {occupiedRooms}</span>
                        <span>Свободно: {availableRooms}</span>
                    </div>
                </div>
                
                {currentBookings.length === 0 ? (
                    <div className="no-bookings">Нет активных бронирований</div>
                ) : (
                    <div className="bookings-grid">
                        {currentBookings.map(booking => (
                            <div key={`${booking.roomNumber}-${booking.guestName}`} className="booking-card">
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
                                        <span className="label">Тип номера:</span>
                                        <span className="value">{booking.roomType}</span>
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
                )}
            </div>
        );
    };

    return (
        <div className="admin-panel">
            {showHotelForm && renderHotelSetupForm()}

            <header className="admin-header">
                <div className="header-content">
                    <h1>Панель управления отелем</h1>
                    <p>Административная панель управления и мониторинга</p>
                    {hotelInitialized && (
                        <div className="header-actions">
                            <button onClick={simulateDay} className="simulate-day-btn">
                                ⏭️ Симулировать следующий день
                            </button>
                            <button onClick={loadStatistics} className="refresh-btn">
                                🔄 Обновить
                            </button>
                            <button 
                                onClick={() => setShowHotelForm(true)}
                                className="setup-btn"
                            >
                                ⚙️ Настройки отеля
                            </button>
                            <button 
                                onClick={resetSimulation}
                                className="reset-btn"
                            >
                                🔄 Сбросить симуляцию
                            </button>
                        </div>
                    )}
                </div>
            </header>

            {/* Сообщения */}
            {message && (
                <div className={`message ${message.includes('✅') ? 'success' : 'error'}`}>
                    {message}
                </div>
            )}

            {hotelInitialized ? (
                <>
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
                </>
            ) : (
                <div className="welcome-screen">
                    <div className="container">
                        <div className="welcome-content">
                            <h2>Добро пожаловать в систему управления отелем!</h2>
                            <p>Для начала работы настройте конфигурацию номеров вашего отеля</p>
                            <button 
                                onClick={() => setShowHotelForm(true)}
                                className="start-setup-btn"
                            >
                                🚀 Начать настройку
                            </button>
                        </div>
                    </div>
                </div>
            )}
        </div>
    );
};

export default AdminPanel;