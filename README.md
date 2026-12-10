# LC76G GNSS Receiver component

A C++ Singleton class to access a LC76G GNSS receiver as an ESP-IDF component. It runs on any ESP32 processor and is built using the ESP-IDF build system in version 5.5+.

The component is implemented as C++ class `Lc76gReceiver`.

This component can be used to configure the LC76G and to retrieve position data from the device.

The component uses an internal task to refresh the internal data every 100, 200, 500 or 1000 ms. The rate can be set with method `setGnssDataRefreshRate()` before initialization.

The LC76G is connected via a UART.
These parameters must be specified before initialization:
* `setUartNum(uart_port_num_t uartNum)` sets which UART will be used
* `setUartBufferSize(uint32_t uartBufferSize)` sets the buffer size for the RX buffers
* `setUartTxPin` sets the GPIO pin used to transmit data to the UART
* `setUartRxPin` sets the GPIO pin used to receive data from the UART

Now the class is initialized with method `initialize()`.

## Connecting the Component and Usage

You need to include `lc76g_receiver.hpp` and initialize the class `Lc76gReceiver`.

This example program shows how to connect to a LC76G GNSS receiver and receive positioning data with 5 Hz refresh frequency (200 ms refresh rate).

The internal data is refreshed from the LC76G every 200 ms.
The program writes the data to the log every 10 seconds by calling the getter methods:

* `int getAngle()` to get the direction of movement
* `int getSpeed()` to get the speed over ground in km/h
* `int getAltitude()` to get the altitude above sea level
* `std::string getValidity()` to get the validity of the position data
* `std::string getLatitudeDeg()` to get the latitude in degrees
* `std::string getLatitudeDegMin()` to get the latitude in degrees and minutes
* `std::string getLatitudeDegMinSec()` to get the latitude in degrees, minutes and seconds
* `std::string getLongitudeDeg()` to get the longitude in degrees
* `std::string getLongitudeDegMin()` to get the longitude in degrees and minutes
* `std::string getLongitudeDegMinSec()` to get the longitude in degrees, minutes and seconds
* `std::string getTime()` to get the time (UTC)
* `std::string getDate()` to get the date (UTC)
* `int getNrOfSats()` to get the number of satellites used in the fix

The internal processing of class Lc76gReceiver can be seen on the DEBUG log (if enabled).

```
/*
 * Example program to use lc76g_receiver functionality with elrebo-de/esp_lc76g_receiver
 */

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "bsp/esp-bsp.h"

#include "lc76g_receiver.hpp"

static const char *tag = "Lc76gReceiver Test";

extern "C" void app_main(void)
{
    // short delay to reconnect logging
    vTaskDelay(pdMS_TO_TICKS(500)); // delay 0.5 seconds

    // enable the next statement to see DEBUG messages from class Lc76gReceiver in the LOG
    //esp_log_level_set("Lc76gReceiver", ESP_LOG_DEBUG);

    ESP_LOGI(tag, "Example Program");

    // start display to initialize bsp
    // to be sure that Grove port A has power
    bsp_display_start();

    // get a pointer to the Lc76gReceiver instance
    Lc76gReceiver* lc76gReceiver = &Lc76gReceiver::getInstance();

    ESP_LOGI(tag, "Initialize Lc76gReceiver");
    lc76gReceiver->setUartNum(UART_NUM_2); // use UART_NUM_2
    lc76gReceiver->setUartBufferSize(2048); // buffer size 2048
    lc76gReceiver->setUartTxPin(32); // GPIO pin to transmit data
    lc76gReceiver->setUartRxPin(33); // GPIO pin to receive data
    lc76gReceiver->setGnssDataRefreshRate(200); // refresh data with 5 Hz (every 200ms)
    lc76gReceiver->initialize(); // initialize LC76G

    // lookup LC76gReceiver data every 10 seconds
    while(true) {
        ESP_LOGI(tag, "-------------------- ----------------");
        ESP_LOGI(tag, "Validity:            %s", lc76gReceiver->getValidity().c_str());
        ESP_LOGI(tag, "Date:                %s", lc76gReceiver->getDate().c_str());
        ESP_LOGI(tag, "Time:                %s", lc76gReceiver->getTime().c_str());
        ESP_LOGI(tag, "LatitudeDegMinSec:   %s", lc76gReceiver->getLatitudeDegMinSec().c_str());
        ESP_LOGI(tag, "LongitudeDegMinSec:  %s", lc76gReceiver->getLongitudeDegMinSec().c_str());
        ESP_LOGI(tag, "Altitude:            %d", lc76gReceiver->getAltitude());
        ESP_LOGI(tag, "Speed:               %d", lc76gReceiver->getSpeed());
        ESP_LOGI(tag, "DirectionOfMovement: %d", lc76gReceiver->getAngle());

        vTaskDelay(pdMS_TO_TICKS(10000)); // delay 10 seconds
    }
}
```

## API
The API of the component is located in the include directory ```include/lc76g_receiver.hpp``` and defines the
C++ class ```Lc76gReceiver```. 

```Lc76gReceiver``` is a Singleton class.

With this call you get a pointer to the Singleton instance:

```C++
    Lc76gReceiver* lc76gReceiver = &Lc76gReceiver::getInstance();
```

With method `getValidity()` the validity of the positioning data can be determined:
* `V` = Data invalid / warning
* `A` = Data valid
* `D` = Differential fix

```C++
/* class Lc76gReceiver
   Class to control and receive data from an LC76G GNSS receiver

   Lc76gReceiver is a Singleton class which connects to the LC76G receiver via UART.

   First configure the UART.
   Then initialize the class.
   Now the other methods are available.

   -
   Source of Singleton class structure - https://stackoverflow.com/a/1008289
   Posted by Loki Astari, modified by community. See post 'Timeline' for change history
   Retrieved 2026-02-01, License - CC BY-SA 4.0
*/

class Lc76gReceiver
{
    public:
        static Lc76gReceiver& getInstance();
        bool isInitialized();

        void setGnssDataRefreshRate(int gnssDataRefreshRate);
        void setUartNum(uart_port_t uartNum);
        void setUartBufferSize(uint32_t uartBufferSize);
        void setUartTxPin(int uartTxPin);
        void setUartRxPin(int uartRxPin);

        void initialize();

        void refreshData(std::string data);

        int getGnssDataRefreshRate();
        int getAngle();
        int getSpeed();
        int getAltitude();
        std::string getValidity();
        std::string getLatitudeDeg();
        std::string getLatitudeDegMin();
        std::string getLatitudeDegMinSec()
        std::string getLongitudeDeg();
        std::string getLongitudeDegMin();
        std::string getLongitudeDegMinSec();
        std::string getTime();
        std::string getDate();
        int getNrOfSats();

    private:
        Lc76gReceiver(); // Constructor
        ~Lc76gReceiver(); // Destructor

        std::string tag_ = "Lc76gReceiver";

        bool initialized_;

        int gnssDataRefreshRate_;
        TaskHandle_t gnssDataTaskHandle_;

        uart_port_t uartNum_;
        uint32_t uartBufferSize_;

        uart_config_t uartConfig_;

        int uartTxPin_;
        int uartRxPin_;

        GenericUart *gnssUart_;

        int angle_;
        int speed_;
        int altitude_;
        std::string validity_;
        std::string latitudeDeg_;
        std::string longitudeDeg_;
        std::string latitudeDegMin_;
        std::string longitudeDegMin_;
        std::string latitudeDegMinSec_;
        std::string longitudeDegMinSec_;
        std::string time_;
        std::string date_;
        int nrOfSats_;

    public:
        Lc76gReceiver(Lc76gReceiver const&) = delete;
        void operator=(Lc76gReceiver const&) = delete;
};
```
# License
This component is provided under the Apache-2.0 license.
