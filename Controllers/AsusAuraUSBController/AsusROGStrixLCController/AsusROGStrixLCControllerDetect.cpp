/*---------------------------------------------------------*\
| AsusROGStrixLCControllerDetect.cpp                        |
|                                                           |
|   Detector for ASUS ROG Strix LC devices                  |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include "AsusAuraUSBControllerDetect.h"
#include "AsusROGStrixLCController.h"
#include "RGBController_AsusROGStrixLC.h"

/*---------------------------------------------------------*\
| ASUS VID                                                  |
\*---------------------------------------------------------*/
#define AURA_USB_VID                                0x0B05

/*---------------------------------------------------------*\
| ROG Strix LC PIDs                                         |
\*---------------------------------------------------------*/
#define ROG_STRIX_LC120_PID                         0x879E

DetectedControllers DetectAsusAuraUSBROGStrixLC(hid_device_info* info, const std::string& name)
{
    return(DetectAuraUSB<AsusROGStrixLCController, RGBController_AsusROGStrixLC>(info, [&name]() { return(name); }));
}

/*---------------------------------------------------------*\
| ROG Strix LC Detectors                                    |
\*---------------------------------------------------------*/
REGISTER_HID_DETECTOR_PU("ASUS ROG Strix LC",   DetectAsusAuraUSBROGStrixLC,    AURA_USB_VID, ROG_STRIX_LC120_PID,  0x00FF, 1);
