/*---------------------------------------------------------*\
| RGBController_AsusAuraUSB.h                               |
|                                                           |
|   RGBController for ASUS Aura USB device                  |
|                                                           |
|   Adam Honse (CalcProgrammer1)                18 Jan 2020 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include "RGBController.h"
#include "AsusAuraUSBController.h"

#define AURA_ADDRESSABLE_MAX_LEDS       500

class RGBController_AuraUSB : public RGBController
{
public:
    RGBController_AuraUSB(std::unique_ptr<AuraUSBController> controller_ptr, unsigned short product_id);
    ~RGBController_AuraUSB();

    void        SetupZones();

    void        DeviceConfigureZone(int zone_idx);

    void        DeviceUpdateLEDs();
    void        DeviceUpdateZoneLEDs(int zone);
    void        DeviceUpdateSingleLED(int led);

    void        DeviceUpdateMode();

    unsigned int GetSharedAddressableLEDLimit() const;

protected:
    void StopAuraController();

    std::unique_ptr<AuraUSBController> controller;
    const unsigned short              product_id;

private:
    std::vector<unsigned int>   leds_channel;
    std::vector<unsigned int>   zones_channel;
    bool                        initializedMode;
    int                         last_mode = 0;
    bool                        shutdown = false;

};
