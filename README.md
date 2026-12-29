# ESP32 Smart Energy Monitor

A software prototype for monitoring a 5 V DC load with an ESP32 and INA219 current sensor. The browser demo uses simulated readings to plot power over time, track energy use, estimate cost and flag high power. Export readings as CSV and compare two sessions in a Python-generated PDF report.

The firmware targets a local Wi-Fi dashboard and an optional OLED display. The [build workflow](.github/workflows/esp32.yml) compiles the sketch for ESP32 Dev Module on changes to the Monitor folder. Physical sensor testing is pending.

[Watch or download the 24-second demo](media/ESP32-Demo.mp4) · [ESP32 build log](https://github.com/rohitb-tech/ESP32-Smart-Energy-Monitor/actions/runs/52598747981) · [Bench checklist](BENCH.md)

![Dashboard showing a simulated 0.107 W load, power trace, alert setting and CSV export](media/dashboard.jpg)

The video opens with a dashboard snapshot, then replays the separate 82-sample simulation at accelerated speed. A 94-second session used an estimated 3.6975 mWh. All displayed readings are simulated.

## Demo results and PDF report

[View the three-page report](Energy-Report.pdf) · [Python report generator](energy_report.py) · [Hardware checklist](BENCH.md)

| Simulated capture | Samples | Sample mean | Peak | Energy change |
|---|---:|---:|---:|---:|
| 94 seconds | 82 | 0.14217 W | 0.22564 W | 3.6975 mWh |
| 600 seconds | 192 | 0.14344 W | 0.22559 W | 24.5256 mWh |

The longer session has seven sampling intervals above two seconds. They account for 62.9% of its estimated energy. The demo uses the power at the end of each interval for that entire interval. Long gaps therefore make the result less reliable. Shading marks those gaps in the voltage, current, power and energy plots.

### Generate a fresh report on Windows

Extract the repository ZIP. From the folder containing `energy_report.py`, open CMD. Export two separate demo sessions from the dashboard to Downloads using the default filenames. Reload the dashboard between sessions. Run these commands to generate a new PDF in Downloads, keeping the repository copy intact.

```cmd
python -m pip install -r requirements.txt
set "REPORT_SCRIPT=%CD%\energy_report.py"
cd /d "%USERPROFILE%\Downloads"
python "%REPORT_SCRIPT%"
start "" "Energy-Report.pdf"
```

The script selects the two highest timestamped `current-*.csv` names in the working directory. Move any previous Energy-Report.pdf you want to keep before running. To specify two inputs, append their quoted paths to the Python command. Use original dashboard demo exports without spreadsheet edits. For a single file, run `python analyze.py data.csv` from the repository root. The paired report excludes device recordings.

## Try it without a board

Download the repository ZIP, extract it and open [dashboard.html](dashboard.html) directly in a modern browser. The **Simulated data** label identifies the generated signal. Lower the alert threshold to 0.05 W to trigger a warning. Change the price per kWh, select a history window and export CSV. No cloud account or home Wi-Fi credentials are needed.

## Hardware and wiring

![Low-voltage wiring diagram](wiring.svg)

Use a classic ESP32 DevKit (WROOM-32), USB data cable, INA219 breakout with R100 shunt, optional 3.3 V compatible 128×64 SSD1306 I²C module, breadboard and wires. For the test load use a 150 Ω, 0.5 W resistor and a separate regulated 5 V bench supply limited to 50 mA. Switch power off before wiring. Keep the 5 V load circuit away from the ESP32 logic rail. Never connect to AC mains or household wiring.

| ESP32 or source | Destination |
|---|---|
| 3V3 | INA219 VCC and OLED VCC |
| GND | Both module grounds, supply negative and resistor end B |
| GPIO21 | Both SDA pins |
| GPIO22 | Both SCL pins |
| 5 V supply positive | INA219 VIN+ |
| INA219 VIN− | Resistor end A |

Use I²C pull-ups to 3.3 V only. The dashed lines in the diagram represent parallel connections on the breadboard. The INA219 senses current in series with the load.

## Flash and connect

1. Install Arduino IDE, the esp32 board package by Espressif Systems, Adafruit SSD1306, Adafruit GFX and Adafruit BusIO. The INA219 driver here reads registers directly.
2. Open [Monitor.ino](Monitor/Monitor.ino) with the two headers in the same directory. Select ESP32 Dev Module and the USB serial port. Verify and upload.
3. Open Serial Monitor at 115200 baud and press EN. The board prints a fresh Wi-Fi password on each boot. Keep that line private. Connect the phone to Current-ESP32, stay connected without internet and visit the printed HTTP address, typically http://192.168.4.1/ .
4. Confirm the **Live · ESP32** indicator. Enable the current-limited test supply. A nominal 5 V across 150 Ω gives about 33.3 mA and 0.167 W. Compare against a reference meter. Disable power before changing connections.

## How the readings work

The sensor runs in its power-on continuous conversion mode at 0x40. Register 2 shifted right by three gives the load voltage in 4 mV steps. Register 1 is signed, with 10 µV per count. Dividing shunt voltage by 0.100 Ω gives amperes. A different shunt needs a conversion change in [meter.h](Monitor/meter.h).

Power = load volts × amperes. Each valid interval adds watts × elapsed milliseconds / 3,600,000 to Wh. Reverse current, invalid reads, overflow flags and voltages above 5.5 V invalidate the sample. Gaps over three seconds are skipped. The device cannot protect a load from a fault. A zero load voltage can be a valid measurement.

The ESP32 tracks energy since boot and serves JSON from /api. The browser polls approximately once a second and retains the latest 3,600 samples in memory. The plot uses sample order. Offline gaps can be identified in the exported timestamps. The device also streams serial CSV independently. A reboot clears device totals. Reloading the page clears browser history. Export before closing. There is no remote storage or background phone notification.

Estimated rupees = Wh × tariff / 1000. ₹8/kWh is an editable example. This covers only the DC load and excludes power supply losses, the ESP32, slab rates, taxes and fees. Alert limits are visual only.

## Verification and development

[Arduino CLI build #1 passed](https://github.com/rohitb-tech/ESP32-Smart-Energy-Monitor/actions/runs/52598747981) for `esp32:esp32:esp32` with ESP32 core 4.0.0. The compiled sketch used 1,034,929 bytes of program storage (78%). Global variables used 52,104 bytes of RAM (15%). Runtime memory use and physical measurements remain unverified.

Run from the repository root with a C++11 compiler, Node.js 18+ and Python 3.

~~~sh
g++ -std=c++11 test_meter.cpp -o test_meter
./test_meter
node test_dashboard.cjs
python analyze.py demo-output.csv
~~~

The meter test covers 5 V × 100 mA for one hour (0.5 Wh), interrupted samples, timer wrap, reverse current, excess voltage and overflow. The Node test uses a mock DOM and API to check demo data, warning, CSV export, live values, cost and offline handling. These checks passed locally. The screenshot shows the offline browser demo. Device Wi-Fi, OLED output and sensor accuracy still need bench verification.

After editing dashboard.html run **python pack.py** to refresh the embedded page before uploading. Use [the bench checklist](BENCH.md) to record results.

[INA219 datasheet](https://www.ti.com/lit/ds/symlink/ina219.pdf) · [Breakout pinout](https://learn.adafruit.com/adafruit-ina219-current-sensor-breakout/pinouts) · [ESP32 Arduino Wi-Fi](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/wifi.html)
