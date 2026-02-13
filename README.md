# K-Type Thermocouple Data Logger

A Qt 5.15.2 application for logging temperature data from 6 channels of K-type thermocouples.

## Features

- **6 Channel Temperature Monitoring**: Read and display temperatures from up to 6 K-type thermocouple channels
- **Offline Simulation Mode**: Test the application without hardware - generates realistic temperature data
- **Serial Communication**: Connect to thermocouple modules via serial port (RS-232/RS-485)
- **Data Logging**: Save temperature data to CSV files with configurable intervals
- **Real-time Charting**: Visualize temperature trends with a real-time graph
- **K-Type Conversion**: Built-in voltage-to-temperature conversion for K-type thermocouples

## Project Structure

```
ThermocoupleDataLogger.pro    # qmake project file
main.cpp                       # Application entry point
mainwindow.h/.cpp/.ui          # Main window UI and logic
thermocouplereader.h/.cpp      # Serial communication with thermocouple module
datalogger.h/.cpp              # CSV data logging functionality
temperaturechart.h/.cpp        # Real-time temperature chart widget
```

## Building

### Requirements
- Qt 5.15.2 or later
- Qt Serial Port module
- C++11 compatible compiler

### Build Steps

```bash
# Generate Makefile
qmake ThermocoupleDataLogger.pro

# Build
make

# Or on Windows with MinGW
mingw32-make

# Or with MSVC
nmake
```

## Simulation Mode

The application includes an **offline simulation mode** for testing without hardware:

### Features
- **6 Simulated Channels** with different temperature patterns:
  - CH1: Room temperature (25°C) with slow sine wave
  - CH2: Rising temperature (45°C) with oscillation
  - CH3: Cooling hot object (85°C) with decay
  - CH4: High temperature (120°C) with high variance
  - CH5: Moderate temperature with step changes
  - CH6: Random walk pattern (60°C)

### Using Simulation Mode
1. Check the **"Simulation Mode"** checkbox in the Connection section
2. The application will auto-connect and start generating data
3. You can log data, view charts, and test all features
4. Uncheck to return to hardware mode

### Simulation Temperature Profiles
Each channel has realistic variations including:
- Random noise (±1-5°C variance)
- Trend oscillations (sine waves)
- Temperature drift over time
- Smooth transitions between values

## Hardware Interface

The application communicates with thermocouple modules via serial port using the following protocol:

### Commands
- `READALL\r\n` - Read all 6 channels
- `READ1\r\n` to `READ6\r\n` - Read specific channel

### Expected Response Format
```
CH1:25.50,CH2:26.30,CH3:24.80,CH4:25.10,CH5:25.60,CH6:24.90
```

### Default Serial Settings
- Baud Rate: 9600
- Data Bits: 8
- Parity: None
- Stop Bits: 1
- Flow Control: None

## Data Output Format

CSV file format:
```csv
Timestamp,Channel_1_C,Channel_2_C,Channel_3_C,Channel_4_C,Channel_5_C,Channel_6_C
2024-01-15 10:30:00.123,25.50,26.30,24.80,25.10,25.60,24.90
2024-01-15 10:30:01.123,25.52,26.32,24.82,25.12,25.62,24.92
```

## K-Type Thermocouple

K-type thermocouples have the following characteristics:
- Temperature Range: -200°C to +1350°C
- Output: ~40.6 μV/°C at 0°C
- Accuracy: ±0.75% (standard) or ±0.4% (special)

## Customization

### Modifying for Different Hardware

Edit `thermocouplereader.cpp` to match your thermocouple module's communication protocol:

```cpp
// In parseChannelData() - customize parsing logic
// Example for different format: "T1=25.5;T2=26.3;..."
QStringList pairs = responseStr.split(';');
for (const QString &pair : pairs) {
    QStringList kv = pair.split('=');
    if (kv.size() == 2) {
        // Parse temperature value
    }
}
```

### Calibration

For accurate measurements, you may need to add cold junction compensation and use the full NIST polynomial coefficients. The current implementation uses simplified linear approximation.

## License

This project is provided as-is for educational and industrial use.

## Troubleshooting

### No serial ports detected
- Ensure the thermocouple module is connected
- Check device drivers are installed
- Run with appropriate permissions (Linux: add user to `dialout` group)
- **Use Simulation Mode** to test without hardware

### Connection fails
- Verify baud rate and other serial settings match your hardware
- Check cable connections
- Try different USB ports

### Incorrect temperature readings
- Verify K-type thermocouples are connected correctly
- Check for proper cold junction compensation
- Calibrate against known temperature reference

### Testing Without Hardware
Enable **Simulation Mode** checkbox to:
- Test all application features without physical hardware
- Generate realistic temperature data patterns
- Verify data logging and charting functionality
- Demo the application to users
