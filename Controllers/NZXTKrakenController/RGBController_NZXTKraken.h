/*---------------------------------------------------------*\
| RGBController_NZXTKraken.h                                |
|                                                           |
|   RGBController for NZXT Kraken                           |
|                                                           |
|   Martin Hartl (inlart)                       04 Apr 2020 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <set>
#include "RGBController.h"
#include "NZXTKrakenController.h"

class RGBController_NZXTKraken : public RGBController
{
public:
    RGBController_NZXTKraken(NZXTKrakenController* controller_ptr, bool supports_zone_modes);
    ~RGBController_NZXTKraken();

    void        SetupZones();

    void        DeviceUpdateLEDs();
    void        DeviceUpdateZoneLEDs(int zone);
    void        DeviceUpdateSingleLED(int led);

    void        DeviceUpdateMode();
    void        DeviceUpdateZoneMode(int zone) override;

private:
    bool HasIndependentZoneModes() const;
    const mode& GetChannelMode(int zone) const;

    std::vector<std::vector<RGBColor>> GetColors
        (
        int zone,
        const mode& channel_mode
        );

    void UpdateChannel
        (
        NZXTKrakenChannel_t channel,
        int zone,
        const mode& channel_mode
        );

    NZXTKrakenController*       controller;
    std::set<unsigned int>      logo_modes;
    int                         default_mode;
};
