/*
 * lc76g_receiver.cpp
 *
 *      Author: christophoberle
 *
 * this work is licenced under the Apache 2.0 licence
 */

#include <string>
#include <vector>
#include <sstream>

#include "sdkconfig.h"
#include "esp_log.h"

#include "lc76g_receiver.hpp"

extern "C" void gnssDataCb(std::string data);

Lc76gReceiver::Lc76gReceiver()
: initialized_(false),
  gnssDataRefreshRate_(200),
  gnssDataTaskHandle_(NULL),
  uartNum_(UART_NUM_2),
  uartBufferSize_(2048),
  uartConfig_({}),
  uartTxPin_(32),
  uartRxPin_(33),
  gnssUart_(NULL),
  angle_(0),
  speed_(0),
  altitude_(0),
  validity_(""),
  latitudeDeg_(""),
  longitudeDeg_(""),
  latitudeDegMin_(""),
  longitudeDegMin_(""),
  latitudeDegMinSec_(""),
  longitudeDegMinSec_(""),
  time_(""),
  date_(""),
  nrOfSats_(0)
{}

Lc76gReceiver& Lc76gReceiver::getInstance() {
    static Lc76gReceiver instance; // Guaranteed to be destroyed. Instantiated on first use.
    return instance;
}

bool Lc76gReceiver::isInitialized() {
    return initialized_;
}

void Lc76gReceiver::setGnssDataRefreshRate(int gnssDataRefreshRate) {
    switch(gnssDataRefreshRate) {
        case 100: // 10 Hz
        case 200: //  5 Hz
        case 500: //  2 Hz
        case 1000://  1 Hz
            gnssDataRefreshRate_ = gnssDataRefreshRate;
            break;
        default:
            ESP_LOGE(tag_.c_str(), "invalid gnssDataRefreshRate specified: %d (not in {100, 200, 500, 1000})", gnssDataRefreshRate);
            break;
    }
    ESP_LOGI(tag_.c_str(), "setGnssRefreshRate: %d", gnssDataRefreshRate_);
}

void Lc76gReceiver::setUartNum(uart_port_t uartNum) {
    uartNum_ = uartNum;
    ESP_LOGI(tag_.c_str(), "setUartNum: %d", uartNum_);
}

void Lc76gReceiver::setUartBufferSize(uint32_t uartBufferSize) {
    uartBufferSize_ = uartBufferSize;
    ESP_LOGI(tag_.c_str(), "setUartBufferSize: %d", uartBufferSize_);
}

void Lc76gReceiver::setUartTxPin(int uartTxPin) {
    uartTxPin_ = uartTxPin;
    ESP_LOGI(tag_.c_str(), "setUartTxPin: %d", uartTxPin_);
}

void Lc76gReceiver::setUartRxPin(int uartRxPin) {
    uartRxPin_ = uartRxPin;
    ESP_LOGI(tag_.c_str(), "setUartRxPin: %d", uartRxPin_);
}

void Lc76gReceiver::initialize() {
    ESP_LOGI(tag_.c_str(), "initialize: Configure GenericUart gnssUart");

    uartConfig_ = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .rx_flow_ctrl_thresh = 0,
#if ESP_IDF_VERSION_MAJOR == 6
        .rx_glitch_filt_thresh = 0,
#endif
        .source_clk = UART_SCLK_DEFAULT,
        .flags = {
           .allow_pd = 0,
           .backup_before_sleep = 0,
        },
    };

    gnssUart_ = new GenericUart(
                 "gnssUart",
                 uartNum_,
                 &uartConfig_,
                 uartTxPin_,
                 uartRxPin_,
                 uartBufferSize_,
                 gnssDataCb,
                 "\n");

    // 1. send PAIR command cold start (using all available data)
    //gnssUart_->writeString("$PAIR006*3C\r\n");
    //vTaskDelay(250 / portTICK_PERIOD_MS); // delay 250 ms

    // 1. alternative: send PAIR command hot start (using all available data)
    gnssUart_->writeString("$PAIR004*3E\r\n");
    vTaskDelay(250 / portTICK_PERIOD_MS); // delay 250 ms

    // 2.a. send PAIR command to enable GAA records
    gnssUart_->writeString("$PAIR062,0,1*3F\r\n");
    vTaskDelay(100 / portTICK_PERIOD_MS); // delay 10 ms

    // 2.b. send PAIR command to enable RMC records
    gnssUart_->writeString("$PAIR062,4,1*3B\r\n");
    vTaskDelay(100 / portTICK_PERIOD_MS); // delay 10 ms

    // 2.c. send PAIR command to enable VTG records
    gnssUart_->writeString("$PAIR062,5,1*3A\r\n");
    vTaskDelay(100 / portTICK_PERIOD_MS); // delay 10 ms

    // 3.a send PAIR command to disable GLL records
    gnssUart_->writeString("$PAIR062,1,0*3F\r\n");
    vTaskDelay(100 / portTICK_PERIOD_MS); // delay 10 ms

    // 3.b. send PAIR command to disable GSA records
    gnssUart_->writeString("$PAIR062,2,0*3C\r\n");
    vTaskDelay(100 / portTICK_PERIOD_MS); // delay 10 ms

    // 3.c. send PAIR command to disable GSV records
    gnssUart_->writeString("$PAIR062,3,0*3D\r\n");
    vTaskDelay(100 / portTICK_PERIOD_MS); // delay 10 ms

    // 4. send PAIR command to set update rate
    switch(gnssDataRefreshRate_) {
        case 100:
            gnssUart_->writeString("$PAIR050,100*22\r\n");
            break;
        case 200:
            gnssUart_->writeString("$PAIR050,200*21\r\n");
            break;
        case 500:
            gnssUart_->writeString("$PAIR050,500*26\r\n");
            break;
        case 1000:
            gnssUart_->writeString("$PAIR050,1000*12\r\n");
            break;
    }
    vTaskDelay(100 / portTICK_PERIOD_MS); // delay 10 ms

    // 4. alternative: send PAIR command to set 1Hz update rate
    //ESP_ERROR_CHECK(gnssUart_->writeString("$PAIR050,1000*12\r\n"));
    //vTaskDelay(100 / portTICK_PERIOD_MS); // delay 10 ms

    initialized_ = true;
}

void Lc76gReceiver::refreshData(std::string data) {
    int i = 0;
    // interpret the NMEA sentences and store current data in private data
    if(data.substr(0, 6) == "$GNGGA") {
        //allMessages.gngga = data;
        std::stringstream gngga(data);

        std::string segment;
        std::vector<std::string> seglist;

        i = 0;
        while(std::getline(gngga, segment, ','))
        {
           i++;
           seglist.push_back(segment);

           if(i>11) break;
        }

        //std::string time(seglist[1]);
        //std::string latitude(seglist[2].append(",").append(seglist[3]));
        //std::string longitude(seglist[4].append(",").append(seglist[5]));
        //std::string quality(seglist[6]);
        std::string numberOfSatellites(seglist[7]);
        //std::string hdop(seglist[8]);
        std::string orthometricHeight(seglist[9]);
        //std::string geoidSeparation(seglist[11]);

        // use orthometricHeight as altitude_
        if(orthometricHeight.length() > 0) {
            altitude_ = std::stoi(orthometricHeight);
        }
        // use nrOfSatellites as nrOfSats_
        if(numberOfSatellites.length() > 0) {
            nrOfSats_ = std::stoi(numberOfSatellites);
        }
        ESP_LOGD(tag_.c_str(), "GNGGA: alt: %d, nrOfSats: %d", altitude_, nrOfSats_);
    }
    else if(data.substr(0, 6) == "$GNRMC") {
        //allMessages.gnrmc = data;
        std::stringstream gnrmc(data);

        std::string segment;
        std::vector<std::string> seglist;

        i = 0;
        while(std::getline(gnrmc, segment, ','))
        {
            i++;
            seglist.push_back(segment);

            if(i>11) break;
        }

        std::string time(seglist[1]);
        validity_ = seglist[2];
        std::string latitude(seglist[3].append(",").append(seglist[4]));
        std::string longitude(seglist[5].append(",").append(seglist[6]));
        //std::string speedOverGroundKnots(seglist[7]);
        //std::string trueTrackAngle(seglist[8]);
        std::string date(seglist[9]);
        //std::string variation(seglist[10].append(",").append(seglist[11]));

        if(validity_ == std::string("A")) {
            // verwende latitude im label widget breite (latitude)
            // format is: ddmm.ffffff,{N|S}
            if(latitude.length() >= 13) {
                latitudeDegMin_ = latitude.substr(0,2).append("°").append(latitude.substr(2,9)).append("'").append(latitude.substr(12,1));
                float floatDeg = std::stof(latitude.substr(0,2)) + std::stof(latitude.substr(2,9)) / 60;
                char deg[20];
                sprintf(deg, "%011.8f", floatDeg);
                if(0 == latitude.substr(12,1).compare("S")) strcpy(deg, std::string("-").append(deg).c_str());
                latitudeDeg_ = std::string(deg);
                float sec = std::stof(latitude.substr(4,7)) * 60;
                char degMinSec[20];
                sprintf(degMinSec, "%s°%s'%7.4f\"%s", latitude.substr(0,2).c_str(), latitude.substr(2,2).c_str(), sec, latitude.substr(12,1).c_str());
                latitudeDegMinSec_ = std::string(degMinSec);
                //ESP_LOGD(tag.c_str(), "Deg: %s, Min: %s, Sec: %7.4f, LatitudeDegMinSec: %s, LatitudeDegMin: %s, LatitudeDeg: %s", latitude.substr(0,2).c_str(), latitude.substr(2,2).c_str(), sec, gnssData.latitudeDegMinSec.c_str(), gnssData.latitudeDegMin.c_str(), gnssData.latitudeDeg.c_str());
            }
            // verwende longitude im label widget laenge (longitude)
            // format is: dddmm.ffffff,{W|E}
            if(longitude.length() >= 14) {
                longitudeDegMin_ = longitude.substr(0,3).append("°").append(longitude.substr(3,9)).append("'").append(longitude.substr(13,1));
                float floatDeg = std::stof(longitude.substr(0,3)) + std::stof(longitude.substr(3,9)) / 60;
                char deg[20];
                sprintf(deg, "%012.8f", floatDeg);
                if(0 == longitude.substr(13,1).compare("W")) strcpy(deg, std::string("-").append(deg).c_str());
                longitudeDeg_ = std::string(deg);
                float sec = std::stof(longitude.substr(5,7)) * 60;
                char degMinSec[20];
                sprintf(degMinSec,"%s°%s'%7.4f\"%s", longitude.substr(0,3).c_str(), longitude.substr(3,2).c_str(), sec, longitude.substr(13,1).c_str());
                longitudeDegMinSec_ = std::string(degMinSec);
                //ESP_LOGD(tag.c_str(), "Deg: %s, Min: %s, Sec: %7.4f, LongitudeDegMinSec: %s, LongitudeDegMin: %s, LongitudeDeg: %s", longitude.substr(0,3).c_str(), longitude.substr(3,2).c_str(), sec, gnssData.longitudeDegMinSec.c_str(), gnssData.longitudeDegMin.c_str(), gnssData.longitudeDeg.c_str());
            }
            // verwende time im label widget uhrzeit (time)
            if(time.length() >= 6) {
                time_ = time.substr(0,2).append(":").append(time.substr(2,2)).append(":").append(time.substr(4,2));
            }
            // verwende date im label widget datum (date)
            if(date.length() >= 6) {
                date_ = date.substr(0,2).append(".").append(date.substr(2,2)).append(".").append(date.substr(4,2));
            }
            ESP_LOGD(tag_.c_str(), "GNRMC: latDegMinSec: %s, latDeg: %s, lonDegMinSec: %s, lonDeg: %s, date: %s, time: %s", latitudeDegMinSec_.c_str(), latitudeDeg_.c_str(), longitudeDegMinSec_.c_str(), longitudeDeg_.c_str(), date_.c_str(), time_.c_str());
        }
        else {
            ESP_LOGD(tag_.c_str(),"$GNRMC not valid!");
        }
    }
    else if(data.substr(0, 6) == "$GNVTG") {
        //allMessages.gnvtg = data;
        std::stringstream gnvtg(data);

        std::string segment;
        std::vector<std::string> seglist;

        i = 0;
        while(std::getline(gnvtg, segment, ','))
        {
           i++;
           seglist.push_back(segment);

           if(i>7) break;
        }

        std::string trueTrackAngle(seglist[1]);
        //std::string magneticTrackAngle(seglist[3]);
        //std::string speedOverGroundKnots(seglist[5]);
        std::string speedOverGroundKilometers(seglist[7]);

        // verwende trueTrackAngle im scale widget (Compass)
        if(trueTrackAngle.length() > 0) {
            angle_ = std::stoi(trueTrackAngle);

        }
        // verwende speedOverGroundKilometers im label widget (tacho)
        if(speedOverGroundKilometers.length() > 0) {
            speed_ = std::stoi(speedOverGroundKilometers);
        }
        ESP_LOGD(tag_.c_str(), "GNVTG: speed: %d, angle: %d", speed_, angle_);
    }
    else ESP_LOGD(tag_.c_str(), "gnssDataCb: unhandled NMEA sentence: %s", data.substr(0, data.find_first_of("\r\n")).c_str());
}

int Lc76gReceiver::getGnssDataRefreshRate() {
    return gnssDataRefreshRate_;
}

int Lc76gReceiver::getAngle() {
    return angle_;
}

int Lc76gReceiver::getSpeed() {
    return speed_;
}

int Lc76gReceiver::getAltitude() {
    return altitude_;
}

std::string Lc76gReceiver::getValidity() {
    return validity_;
}

std::string Lc76gReceiver::getLatitudeDeg() {
    return latitudeDeg_;
}

std::string Lc76gReceiver::getLatitudeDegMin() {
    return latitudeDegMin_;
}

std::string Lc76gReceiver::getLatitudeDegMinSec() {
    return latitudeDegMinSec_;
}

std::string Lc76gReceiver::getLongitudeDeg() {
    return longitudeDeg_;
}

std::string Lc76gReceiver::getLongitudeDegMin() {
    return longitudeDegMin_;
}

std::string Lc76gReceiver::getLongitudeDegMinSec() {
    return longitudeDegMinSec_;
}

std::string Lc76gReceiver::getTime() {
    return time_;
}

std::string Lc76gReceiver::getDate() {
    return date_;
}

int Lc76gReceiver::getNrOfSats() {
    return nrOfSats_;
}


Lc76gReceiver::~Lc76gReceiver() {
    if(gnssDataTaskHandle_) vTaskDelete(gnssDataTaskHandle_);
}

extern "C" void gnssDataCb(std::string data) {
    Lc76gReceiver *lc76gReceiver = &Lc76gReceiver::getInstance(); // get pointer to class instance
    lc76gReceiver->refreshData(data); // call refreshData()
}

