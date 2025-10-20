import React from 'react'
import ReactDOM from 'react-dom/client'
import HotelBooking from './HotelBooking/HotelBooking';

const rootElement = document.getElementById('root');
const reactRoot = ReactDOM.createRoot(rootElement);

reactRoot.render(
  <HotelBooking />,
)
