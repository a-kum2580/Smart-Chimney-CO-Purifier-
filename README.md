Smart Chimney CO Purifier

A real-time embedded system for monitoring carbon monoxide emissions in Ugandan industrial settings (bakeries, schools, kilns).
🔍 Overview

The system monitors CO levels before and after a chimney filter using dual MQ-7 sensors, calculates purification efficiency, and provides instant alerts via LEDs/buzzer plus a live WebSocket dashboard.

Note: The hopcalite catalyst for CO oxidation is not yet integrated due to local sourcing challenges, but the monitoring framework is complete and ready for future catalyst installation.
⚡ Quick Start

    Upload smart_chimney_co_purifier.ino to Arduino UNO R4 WiFi

    Update WiFi credentials in the code

    Connect sensors (A1: upstream, A2: downstream, D2: temperature)

    Power on and navigate to the displayed IP in a browser

🎯 Key Features

    ✅ Dual-sensor CO monitoring (20-2000 ppm)

    ✅ Real-time efficiency calculation

    ✅ WebSocket dashboard with live graphs

    ✅ Visual (RGB LED) + audible (buzzer) alerts

    ✅ Temperature compensation via DS18B20

    ✅ Ready for hopcalite catalyst integration

🚨 Alert Thresholds

    Safe: <250 ppm → Green LED

    Warning: 250-399 ppm → Yellow LED

    Danger: ≥400 ppm → Red LED + Buzzer

🔮 Next Steps

    Source hopcalite catalyst locally via UMA

    Add GSM module for SMS alerts

    Pilot deployment in Ugandan bakeries/schools

    Develop mobile app for monitoring

Author: Anna Akumu | Uganda Christian University | CSC2227 Embedded Systems
Status: Monitoring framework complete, catalyst integration pending
