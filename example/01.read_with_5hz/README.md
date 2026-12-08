# Lc76gReceiver Test (read with 5Hz)

This program uses class Lc76gReceiver on a M5STACK CORE2 V1.1 system 
* to initialize the receiver on UART_NUM_2, with a buffer size of 2048 bytes, using tx pin 32 and rx pin 33
* to reset GNSS receiver (hot start), 
* to request only needed NMEA sentences ($GNGGA, $GNRMC and $GNVTG),
* to set data rate to 5 Hz (200ms),
* to write data into the classes private data and
* to log some data every minute.

If the statement `esp_log_level_set("Lc76gReceiver", ESP_LOG_DEBUG);` is enabled, DEBUG messages are written from class `Lc76gReceiver`.

# License
This component is provided under the Apache-2.0 license.
