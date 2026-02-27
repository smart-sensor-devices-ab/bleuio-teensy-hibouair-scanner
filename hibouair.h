//
// This file declares the structure of an advertisement from a HibouAir sensor device.
//

#pragma once

#include <ArduinoJson.h>
#include <ArduinoJson.hpp>
#include <assert.h>

#pragma pack(1)
struct HibouAir
{
    enum HibouAirType
    {
        Unknown = 0x00,
        TempHumSensor = 0x02,
        PmSensor = 0x03,
        Co2Sensor = 0x04,
        No2OutdoorWifi = 0x05,
        Co2Battery = 0x06,
        No2OutdoorLtemNbiot = 0x07,
        PirSensor = 0x08,
        Co2Noise = 0x09,
        DuoMaster = 0x0A,
        DuoSlave = 0x0B,
        Matrix = 0x14
    };

    enum voc_kind : uint8_t
    {
        OLD = 0,   // old deprecated kind
        RES = 1,   // resistance
        PPM = 2,
        IAQ = 3
    };

    uint8_t header[5];     // BLE misc header stuff
    uint16_t mfid;         // the manufacturer id of the device
    uint8_t beacon_nr;     // type of beacon
    uint8_t board_type;    // type of device
    uint8_t board_id[3];   // unique board id
    uint16_t als_noise;    // ambient light sensor
    uint16_t bar;          // pressure
    int16_t temp;          // temperature
    uint16_t hum;          // humidity
    uint16_t voc;          // volatile organic compounds
    uint16_t pm1_0;        // particle matter PM1.0
    uint16_t pm2_5;        // particle matter PM2.5
    uint16_t pm10;         // particle matter PM10.0
    uint16_t co2;          // carbon dioxide
    uint8_t voc_type;      // 0 = old, 1 = resistance, 2 = ppm, 3 = IAQ

    HibouAir(JsonDocument &doc)
    {
        const char *data = doc["data"];
        char *p = const_cast<char *>(data);

        // Serial.println(data);

        mfid = uint16_t(hex2short(p + 2 * offsetof(HibouAir, mfid)));
        beacon_nr = uint8_t(hex2byte(p + 2 * offsetof(HibouAir, beacon_nr)));
        if (beacon_nr == 5) {
            board_type = uint8_t(hex2byte(p + 2 * offsetof(HibouAir, board_type)));
            board_id[0] = uint8_t(hex2byte(p + 2 * offsetof(HibouAir, board_id)));
            board_id[1] = uint8_t(hex2byte(p + 2 * offsetof(HibouAir, board_id) + 2));
            board_id[2] = uint8_t(hex2byte(p + 2 * offsetof(HibouAir, board_id) + 4));
            als_noise = uint16_t(hex2short(p + 2 * offsetof(HibouAir, als_noise)));
            bar = uint16_t(hex2short(p + 2 * offsetof(HibouAir, bar)));
            temp = int16_t(hex2short(p + 2 * offsetof(HibouAir, temp)));
            hum = uint16_t(hex2short(p + 2 * offsetof(HibouAir, hum)));
            voc = uint16_t(hex2short(p + 2 * offsetof(HibouAir, voc)));
            pm1_0 = uint16_t(hex2short(p + 2 * offsetof(HibouAir, pm1_0)));
            pm2_5 = uint16_t(hex2short(p + 2 * offsetof(HibouAir, pm2_5)));
            pm10 = uint16_t(hex2short(p + 2 * offsetof(HibouAir, pm10)));
            co2 = uint16_t(hex2short(p + 2 * offsetof(HibouAir, co2)));
            voc_type = uint8_t(hex2short(p + 2 * offsetof(HibouAir, voc_type)));
        }
    }

    int hex2int(char ch)
    {
        if (ch >= '0' && ch <= '9')
            return ch - '0';
        if (ch >= 'A' && ch <= 'F')
            return ch - 'A' + 10;
        if (ch >= 'a' && ch <= 'f')
            return ch - 'a' + 10;
        return -1;
    }

    int hex2byte(char *s)
    {
        return (hex2int(*s) << 4) + hex2int(*(s + 1));
    }

    int hex2short(char *s)
    {
        return uint16_t(hex2byte(s)) | uint16_t(hex2byte(s + 2) << 8);
    }

    uint32_t getId()
    {
        uint32_t id = 0;

        for (int i = 0; i < 3; ++i) {
            id <<= 8;
            id += board_id[i];
        }

        return id;
    }

    uint16_t getAls()
    {
        return als_noise;
    }

    uint16_t getNoise()
    {
        uint16_t noise = (als_noise << 8) & 0xff;
        noise |= als_noise >> 8;
        return noise;
    }

    float getBar()
    {
        return bar / 10.0f;
    }

    float getTemp()
    {
        return temp / 10.0f;
    }

    float getHum()
    {
        return hum / 10.0f;
    }

    uint16_t getVoc()
    {
        return voc;
    }

    float getPM1_0()
    {
        return float(pm1_0) / 10.0;
    }

    float getPM2_5()
    {
        return float(pm2_5) / 10.0;
    }

    float getPM10()
    {
        return float(pm10) / 10.0;
    }

    uint16_t getCo2()
    {
        return (co2 & 0xff) << 8 | ((co2 >> 8) & 0xff);
    }

    uint16_t getVocType()
    {
        return voc_type;
    }

    voc_kind getVocKind()
    {
        return static_cast<voc_kind>(voc_type);
    }
};
#pragma pack()

static_assert(sizeof(HibouAir) >= 30, "Unexpected size of struct HibouAir!");
