# Soil Moisture Monitor (RP2040 \+ MQTT \+ Node-RED \+ Telegram)

A soil-moisture monitor that publishes readings over MQTT, shows them on a live Node-RED dashboard, and sends a Telegram alert when the plant needs water. The board also reports whether it is online, using MQTT retained messages and a Last Will, so a dead board is not mistaken for a healthy plant.

## What it does

- Reads a capacitive soil-moisture sensor, averages 10 samples, and converts the result to a 0-100% value.  
- Publishes the value to MQTT every 5 seconds.  
- Shows the value on a Node-RED dashboard tank style gauge.  
- Sends a Telegram alert once when moisture drops below a threshold, then re-arms only after it recovers (hysteresis), so you are not spammed.  
- Publishes `online` / `offline` status on a retained topic. If the board loses power or WiFi, the broker publishes `offline` for it (MQTT Last Will).

## Architecture

```
capacitive sensor -> Nano RP2040 Connect --WiFi/MQTT--> Mosquitto (laptop) --> Node-RED
                                                                               |-- dashboard gauge
                                                                               |-- alert logic --> Telegram bot
                                                                               '-- status logic --> Telegram bot
```

| Topic | Payload | Notes |
| :---- | :---- | :---- |
| `plant/moisture` | moisture percent as text, one decimal | published every 5 s |
| `plant/status` | `online` / `offline` | retained; `offline` is the Last Will |

## Hardware

| Part | Notes |
| :---- | :---- |
| Arduino Nano RP2040 Connect | 3.3 V logic, built-in WiFi |
| Capacitive soil-moisture sensor, v2.0.0 |  |
| Breadboard and jumper wires |  |

### Wiring

| Sensor pin | Board pin |
| :---- | :---- |
| GND | GND |
| VCC | 3V3 |
| AOUT | A0 |

A0 is one of the board's four ADC pins on the RP2040 itself. A4 and A5 are the I2C pins and are not used for analog input here.

## Software and setup

### 1\. Firmware

1. Install the Arduino IDE 2.x and the **Arduino Mbed OS Nano Boards** package.  
2. Install the libraries **WiFiNINA** and **PubSubClient**.  
3. Copy the credentials template and fill in your own values:

```
cp Personal_ids.example.h Personal_ids.h
```

   `Personal_ids.h` holds your WiFi name, WiFi password and MQTT broker address. It is listed in `.gitignore` and must never be committed.

   

4. Open `plant_monitor.ino` (the sketch folder must be named `plant_monitor`, matching the file), select **Arduino Nano RP2040 Connect**, and upload.

### 2\. MQTT broker (Mosquitto, Ubuntu)

```
sudo apt install -y mosquitto mosquitto-clients
```

Mosquitto 2.x only accepts local connections by default. To let the board connect, create `/etc/mosquitto/conf.d/local.conf` containing:

```
listener 1883
allow_anonymous true
```

Then restart it with `sudo systemctl restart mosquitto`. This configuration has no authentication and is meant for a trusted home network only.

Test with:

```
mosquitto_sub -h <broker-ip> -t plant/moisture -v
```

### 3\. Node-RED

1. Install Node-RED and, from the palette manager, `@flowfuse/node-red-dashboard` and `node-red-contrib-telegrambot`.  
2. Import the flow from `nodered/flows.json`.   
3. Create the Telegram bot (see below), then enter its token in the Telegram node's bot configuration.  
4. Replace `YOUR_CHAT_ID` in the alert function nodes with your own chat ID.  
5. Deploy.

### 4\. Telegram bot

1. In Telegram, message **@BotFather**, send `/newbot`, and follow the prompts. It gives you a **token**.  
2. Open a chat with your new bot and press **Start**. A bot cannot message you first.  
3. Find your chat ID: add a **telegram receiver** node wired to a debug node, send the bot a message, and read the chat ID from the debug output.

The token goes only into Node-RED's bot configuration. Never commit it or put it in the sketch.

## How the alert logic works

- **Calibration:** raw ADC counts are mapped linearly: 845 counts (dry air) \= 0%, 345 counts (water) \= 100%, and results are clamped to 0-100.  
- **Smoothing:** the sketch averages 10 ADC samples per reading.  
- **Alert:** a Node-RED function sends one Telegram message when moisture falls below **30%** and re-arms only after it rises above **40%.** Two different thresholds (hysteresis) stop repeated alerts when the reading hovers near the limit.  
- **Status:** the board connects with a Last Will of `offline` on `plant/status` and publishes a retained `online` after each successful connection. A Node-RED function turns `offline` / `online` into Telegram messages.

## Results

| Measurement | Value |
| :---- | :---- |
| Raw noise, dry air, no averaging | about 3 counts (843-846) |
| Noise with 10-sample average | about 1 count (843-844) |
| Alert latency (probe pulled out to Telegram message) | about 5-7 s (two trials) |
| Offline detection time (power removed to `offline` message) | 22s |

## Known limitations

- **Moisture varies with depth.** After watering, readings were about 22% near the surface and 96% deeper in the same pot, so the reading depends on how the probe is placed.   
- **The alert threshold is a placeholder.** It should be chosen from logged dry-down data for this plant.  
- **Alerts depend on the laptop** running Mosquitto and Node-RED, and on home internet for Telegram.  
- **The broker address is hard-coded** in `Personal_ids.h`. If the router gives the laptop a new address, the board cannot connect until it is updated. A DHCP reservation on the router avoids this.  
- **The sampling loop is blocking** (it waits while averaging), which is acceptable here but does not scale to a multi-task design.

## Possible next steps

- Log readings to InfluxDB and Grafana and set the threshold from the dry-down curve.  
- Run Mosquitto and Node-RED on an always-on device such as a Raspberry Pi.  
- Add MQTT authentication.  
- Add auto-watering with a pump and flow sensor.

## Repository layout

```
plant_monitor.ino          firmware
Personal_ids.example.h     credentials template (copy to Personal_ids.h)
nodered/flows.json         Node-RED flow (credentials and chat ID removed)   
.gitignore                 keeps Personal_ids.h out of the repo
```

## Notes

Built as a hands-on project covering sensor interfacing, MQTT messaging, dashboarding, and failure detection. 