/*
 * lc76g_receiver.hpp
 *
 *      Author: christophoberle
 *
 * this work is licenced under the Apache-2.0 licence
 */

#ifndef LC76G_RECEIVER_HPP_
#define LC76G_RECEIVER_HPP_

#include <string>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "generic_uart.hpp"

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
        std::string getLatitudeDegMinSec();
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

#endif /* LC76G_RECEIVER_HPP_ */
