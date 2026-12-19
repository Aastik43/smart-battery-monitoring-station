# Smart Battery Monitoring Station

I built an ESP32 battery monitoring station with an OLED display that monitors battery levels of my MacBook Pro, iPad, iPhone, and Soundcore Sport X20 earbuds using Wi-FI and Bluetooth Low Energy (BLE).

![Finished Project](Images%26Videos/OLED_ESP32.jpeg)

## Motivation

During exam season, I would forget to charge my devices that were crucial in preparation. Most of my apple devices were old and wouldn't show the status of all my apple devices, and my earbuds isn't an Apple product. 

## Demonstration

[Watch automatic battery update demonstration](Images%26Videos/mac_battery_update.mp4)

### Hardware
- ESP32 development board
- SSD1306 128x64 OLED
- Jumper wires

## System Architecture

```mermaid
graph TD
    A["iPhone / iPad / MacBook"] --> B["Apple Shortcuts"]
    B -->|Wi-Fi / HTTP GET| C["ESP32"]
    D["Soundcore Sport X20"] <-->|BLE / GATT| C
    C -->|I2C| E["OLED Display"]
```

## Implementation

### Wi-Fi Communication

For iPad/Mac/iPhone, I created automations for a shortcut titled DEVICE_Battery. The shortcut sent an HTTP request to a server hosted by my ESP32. 

Example request:

`http://<ESP32_IP_ADDRESS_PLACEHOLDER>/battery?device=iPhone&level=X`

[View MacBook Shortcut](Images%26Videos/mac_shortcuts.png)

The firmware validates the name of the device and its battery status by using the HTTP request. Then, it updates the corresponding battery variable for the device and displays the reading on the OLED.

### Bluetooth Communication

Since Soundcore Sport X20 doesn't use standard Bluetooth protocol, I had to investigate its BLE services and characteristics. I transmitted a request command to its write characteristic and subscribed to its notify characteristic. Then, I analyzed the returned data.

Example response:

`09 FF 00 00 01 01 03 0D 00 05 05 03 27`

The `03` value at index 11 matched the charging case's three-bar battery reading. The `05 05` values at index 9 and 10 matched with the battery of the left and right earbuds. 

[View BLE service investigation](Images%26Videos/ble_services.png)

## Engineering Challenges (Challenge | Fix)

- Computer didn't detect ESP32 in any COM ports | downloaded the CP2102 USB-to-serial driver.
- Adding Bluetooth along with Wi-Fi used too much of flash partition memory on ESP32 | freed up memory by not allocated any memory to wireless updates. 
- ESP32 never detected X20 | figured out X20 is only detected when connected to a device (BLE behavior versus Bluetooth Classic).

## Skills Developed

- Embedded C++ programming
- HTTP server implementation
- BLE and GATT communication
- Proprietary protocol investigation
- Cross-device automation

## Limitations and Future Improvements (Limitation | Possible Improvement )

- X20 battery updating is not automated, you need to press EN button to update battery | Implement periodic battery requests without interrupting Wi-Fi communnication.
- Since my iPad and iPhone were outdated, the shortcut automation only happens every 5% | Investigate possible Bluetooth communication. 
- The system uses unencrypted HTTP requests | Implement HTTPS encryption.

## Source Code

[View ESP32 firmware](battery_monitor_folder/)

Replace the Wi-Fi credential placeholders with your own network credentials before uploading the firmware to an ESP32.
