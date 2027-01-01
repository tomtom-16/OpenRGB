/*---------------------------------------------------------*\
| RGBController_AsusAuraMainboard.cpp                       |
|                                                           |
|   RGBController for ASUS Aura mainboard                   |
|                                                           |
|   rytypete                                    30 Aug 2023 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include "RGBController_AsusAuraMainboard.h"

/**------------------------------------------------------------------*\
    @name Asus Aura USB Mainboard
    @category Motherboard
    @type USB
    @save :white_check_mark:
    @direct :white_check_mark:
    @effects :white_check_mark:
    @detectors DetectAsusAuraUSBMotherboards
    @comment The Asus Aura USB Mainboard controller applies to most
        AMD and Intel mainboards from the x570 chipset onwards.
\*-------------------------------------------------------------------*/

RGBController_AuraMainboard::RGBController_AuraMainboard(std::unique_ptr<AuraMainboardController> controller_ptr, unsigned short product_id) :
    RGBController_AuraUSB(std::move(controller_ptr), product_id)
{
    description = "ASUS Aura USB Mainboard Device";
    const bool is_b660f = product_id == AURA_MOTHERBOARD_3_PID && name == "ASUS ROG STRIX B660-F GAMING WIFI";

    /*-------------------------------------------------------*\
    | Add manual save flag to all modes except direct mode    |
    \*-------------------------------------------------------*/
    for(unsigned int mode_idx = 0; mode_idx < modes.size(); mode_idx++)
    {
        mode& effect = modes[mode_idx];
        if(effect.value != AURA_MODE_DIRECT)
        {
            effect.flags |= MODE_FLAG_MANUAL_SAVE;
        }

        if(is_b660f && (effect.value == AURA_MODE_BREATHING
                    || effect.value == AURA_MODE_FLASHING
                    || effect.value == AURA_MODE_CHASE_FADE
                    || effect.value == AURA_MODE_CHASE))
        {
            effect.colors[0] = ToRGBColor(32, 32, 32);
        }
    }
}

RGBController_AuraMainboard::~RGBController_AuraMainboard()
{
    StopAuraController();
}

void RGBController_AuraMainboard::DeviceUpdateShutdownEffect()
{
    unsigned char red = 0;
    unsigned char grn = 0;
    unsigned char blu = 0;

    if(modes[active_mode].color_mode == MODE_COLORS_MODE_SPECIFIC)
    {
        red = RGBGetRValue(modes[active_mode].colors[0]);
        grn = RGBGetGValue(modes[active_mode].colors[0]);
        blu = RGBGetBValue(modes[active_mode].colors[0]);
    }

    for(unsigned int zone_idx = 0; zone_idx < zones.size(); zone_idx++)
    {
        AuraDeviceInfo device_info = controller->GetAuraDevices()[zone_idx];

        /*---------------------------------------------------*\
        | Shutdown effect only works with onboard lighting    |
        \*---------------------------------------------------*/
        if(device_info.device_type == AuraDeviceType::FIXED && zones[zone_idx].leds_count > 0)
        {
            static_cast<AuraMainboardController*>(controller.get())->SetMode(zone_idx, modes[active_mode].value, red, grn, blu, true);
        }
    }
}

void RGBController_AuraMainboard::DeviceSaveMode()
{
    DeviceUpdateMode();
    DeviceUpdateShutdownEffect();
    static_cast<AuraMainboardController*>(controller.get())->SendCommit();
}
