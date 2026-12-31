/*---------------------------------------------------------*\
| RGBController_AsusAuraMainboard.h                         |
|                                                           |
|   RGBController for ASUS Aura mainboard                   |
|                                                           |
|   rytypete                                    30 Aug 2023 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include "RGBController_AsusAuraUSB.h"
#include "AsusAuraMainboardController.h"

class RGBController_AuraMainboard : public RGBController_AuraUSB
{
public:
    RGBController_AuraMainboard(std::unique_ptr<AuraMainboardController> controller_ptr, unsigned short product_id);

    ~RGBController_AuraMainboard() override;

    void        DeviceSaveMode() override;

private:
    void        DeviceUpdateShutdownEffect();
};
