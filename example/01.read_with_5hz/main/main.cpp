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
