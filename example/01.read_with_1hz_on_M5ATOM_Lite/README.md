# Lc76gReceiver Test (read with 1Hz on an M5ATOM Lite)

This program uses class Lc76gReceiver on an M5ATOM Lite system 
* to initialize the receiver on UART_NUM_2, with a buffer size of 2048 bytes, using tx pin 26 and rx pin 32
* to reset GNSS receiver (hot start), 
* to request only needed NMEA sentences (\$GNGGA, \$GNRMC and \$GNVTG),
* to set data rate to 1 Hz (1000ms),
* to write data into the classes private data and
* to log some data every 10 seconds.

## Build, Flash and Run

* Go to the example directory
* Enable your ESP-IDF environment with something like `source "/path/to/your/espressif/installation/.espressif/tools/activate_idf_v6.1.sh"`
* Set the target chip: `idf.py set-target esp32`
* Build the program: `idf.py buid`
* Flash and run: `idf.py -b 115200 flash monitor`

If the statement `esp_log_level_set("Lc76gReceiver", ESP_LOG_DEBUG);` is enabled, DEBUG messages are written from class `Lc76gReceiver`.

## License
This component is provided under the Apache-2.0 license.
