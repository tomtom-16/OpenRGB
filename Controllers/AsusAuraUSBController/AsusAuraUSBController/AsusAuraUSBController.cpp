/*---------------------------------------------------------*\
| AsusAuraUSBController.cpp                                 |
|                                                           |
|   Driver for ASUS Aura USB device                         |
|                                                           |
|   Martin Hartl (inlart)                       25 Apr 2020 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <cstring>
#include <stdexcept>
#include <utility>
#include "AsusAuraUSBController.h"
#include "LogManager.h"
#include "StringUtils.h"

AuraUSBController::AuraUSBController(HIDHandle dev_handle, const char* path, const std::string& dev_name) :
    dev(std::move(dev_handle)),
    location(path),
    name(dev_name)
{
    GetFirmwareVersion();
    GetConfigTable();
}

unsigned int AuraUSBController::GetChannelCount()
{
    return((unsigned int)device_info.size());
}

std::string AuraUSBController::GetDeviceLocation()
{
    return("HID: " + location);
}

std::string AuraUSBController::GetDeviceName()
{
    return(name);
}

std::string AuraUSBController::GetSerialString()
{
    wchar_t serial_string[128];
    int ret = hid_get_serial_number_string(dev.get(), serial_string, 128);

    if(ret != 0)
    {
        return("");
    }

    return(StringUtils::wstring_to_string(serial_string));
}

std::string AuraUSBController::GetDeviceVersion()
{
    return(std::string(version));
}

const std::vector<AuraDeviceInfo>& AuraUSBController::GetAuraDevices() const
{
    return(device_info);
}

bool AuraUSBController::ClearReadBuffer()
{
    unsigned char report[65];

    for(int report_idx = 0; report_idx < 64; report_idx++)
    {
        int result = hid_read_timeout(dev.get(), report, sizeof(report), 10);

        if(result < 0)
        {
            LOG_WARNING("[AsusAuraUSB] HID read failed while draining stale reports");
            return(false);
        }

        if(result == 0)
        {
            break;
        }
    }

    return(true);
}

bool AuraUSBController::WriteReport(const unsigned char* report, size_t size)
{
    int result = hid_write(dev.get(), report, size);

    if(result == (int)size)
    {
        return(true);
    }

    if(report[1] == AURA_CONTROL_MODE_DIRECT)
    {
        std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

        if(now < next_direct_error_log)
        {
            return(false);
        }

        next_direct_error_log = now + std::chrono::seconds(5);
    }

    LOG_WARNING("[AsusAuraUSB] %s: HID write for command %02X returned %d (expected %zu)",
                name.c_str(), report[1], result, size);
    return(false);
}

int AuraUSBController::ReadReport(unsigned char* report, size_t size, int timeout, unsigned char command)
{
    int result = hid_read_timeout(dev.get(), report, size, timeout);

    if(result < 0)
    {
        LOG_WARNING("[AsusAuraUSB] %s: HID read failed for command %02X (status %d)",
                    name.c_str(), command, result);
    }

    return(result);
}

void AuraUSBController::GetConfigTable()
{
    unsigned char report[65] = {0xEC, AURA_REQUEST_CONFIG_TABLE};

    if(!ClearReadBuffer() || !WriteReport(report, sizeof(report)))
    {
        throw std::runtime_error("could not send the configuration table request");
    }

    int result = ReadReport(report, sizeof(report), AURA_READ_TIMEOUT_MS, AURA_REQUEST_CONFIG_TABLE);

    if(result <= 0)
    {
        throw std::runtime_error(result == 0 ? "configuration table read timed out" : "configuration table read failed");
    }

    if(result < (int)(4 + sizeof(config_table)))
    {
        throw std::runtime_error("short configuration table reply (" + std::to_string(result) + " bytes)");
    }

    if(report[1] != 0x30)
    {
        throw std::runtime_error("unexpected configuration table reply ID " + std::to_string(report[1]));
    }

    memcpy(config_table, &report[4], sizeof(config_table));

    for(unsigned int idx = 0; idx < sizeof(config_table); idx += 6)
    {
        LOG_DEBUG("[AsusAuraUSB] Config table [%u]: %02X %02X %02X %02X %02X %02X", idx,
                  config_table[idx], config_table[idx + 1], config_table[idx + 2],
                  config_table[idx + 3], config_table[idx + 4], config_table[idx + 5]);
    }
}

void AuraUSBController::GetFirmwareVersion()
{
    unsigned char report[65] = {0xEC, AURA_REQUEST_FIRMWARE_VERSION};

    if(!ClearReadBuffer() || !WriteReport(report, sizeof(report)))
    {
        return;
    }

    int result = ReadReport(report, sizeof(report), AURA_READ_TIMEOUT_MS, AURA_REQUEST_FIRMWARE_VERSION);

    if(result < (int)(1 + sizeof(version)) || report[1] != 0x02)
    {
        LOG_DEBUG("[AsusAuraUSB] Firmware reply unavailable or invalid (read status %d)", result);
        return;
    }

    memcpy(version, &report[2], sizeof(version) - 1);
    LOG_INFO("[AsusAuraUSB] Firmware: %s", version);
}

void AuraUSBController::SendDirect
    (
    unsigned char   device,
    unsigned short  led_count,
    RGBColor*  colors
    )
{
    unsigned char usb_buf[65];
    unsigned char command           =      device;
    unsigned char leds_offset       =      0x00;
    unsigned char leds_in_packet    =      LEDS_PER_PACKET;
    unsigned short leds_configured  =      0;

    while(leds_configured < led_count)
    {
        if(leds_configured + leds_in_packet < led_count)
        {
            leds_configured += leds_in_packet;
        }
        else
        {
            command |= AURA_DIRECT_CMD_APPLY;
            leds_in_packet = led_count - leds_configured;
            leds_configured = led_count;
        }

        /*-----------------------------------------------------*\
        | Zero out buffer                                       |
        \*-----------------------------------------------------*/
        memset(usb_buf, 0x00, sizeof(usb_buf));

        /*-----------------------------------------------------*\
        | Set up message packet                                 |
        \*-----------------------------------------------------*/
        usb_buf[0x00]   = 0xEC;
        usb_buf[0x01]   = AURA_CONTROL_MODE_DIRECT;
        usb_buf[0x02]   = command;
        usb_buf[0x03]   = leds_offset;
        usb_buf[0x04]   = leds_in_packet;

        /*-----------------------------------------------------*\
        | Copy in color data bytes                              |
        \*-----------------------------------------------------*/
        for(unsigned char led_idx = 0; led_idx < leds_in_packet; led_idx++)
        {

            usb_buf[0x05 + (led_idx * 3)] = RGBGetRValue(colors[leds_configured - leds_in_packet + led_idx]);
            usb_buf[0x06 + (led_idx * 3)] = RGBGetGValue(colors[leds_configured - leds_in_packet + led_idx]);
            usb_buf[0x07 + (led_idx * 3)] = RGBGetBValue(colors[leds_configured - leds_in_packet + led_idx]);
        }

        /*-----------------------------------------------------*\
        | Send packet                                           |
        \*-----------------------------------------------------*/
        if(!WriteReport(usb_buf, sizeof(usb_buf)))
        {
            return;
        }

        leds_offset += leds_in_packet;

        if(leds_configured > 255)
        {
            command |= AURA_DIRECT_CMD_8BIT_OVERFLOW;
            leds_offset = leds_configured - 256;
        }
    }
}
