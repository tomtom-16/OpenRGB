/*---------------------------------------------------------*\
| AsusAuraUSBControllerDetect.cpp                           |
|                                                           |
|   Detector for ASUS Aura USB devices                      |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <hidapi.h>
#include <stdexcept>
#include "DetectionManager.h"
#include "AsusAuraAddressableController.h"
#include "AsusAuraMainboardController.h"
#include "RGBController_AsusAuraUSB.h"
#include "RGBController_AsusAuraMainboard.h"
#include "dmiinfo.h"

/*---------------------------------------------------------*\
| ASUS VID                                                  |
\*---------------------------------------------------------*/
#define AURA_USB_VID                                0x0B05

/*---------------------------------------------------------*\
| Motherboard PIDs                                          |
\*---------------------------------------------------------*/
#define AURA_ADDRESSABLE_1_PID                      0x1867
#define AURA_ADDRESSABLE_2_PID                      0x1872
#define AURA_ADDRESSABLE_3_PID                      0x18A3
#define AURA_ADDRESSABLE_4_PID                      0x18A5
#define AURA_MOTHERBOARD_1_PID                      0x18F3
#define AURA_MOTHERBOARD_2_PID                      0x1939
#define AURA_MOTHERBOARD_3_PID                      0x19AF
#define AURA_MOTHERBOARD_4_PID                      0x1AA6
#define AURA_MOTHERBOARD_5_PID                      0x1BED
#define AURA_LIQUID_COOLER_1_PID                    0x1B29

/*---------------------------------------------------------*\
| Monitor PIDs                                              |
\*---------------------------------------------------------*/
#define AURA_ROG_STRIX_XG27AQ_PID                   0x198C
#define AURA_ROG_STRIX_XG27AQM_PID                  0x19BB
#define AURA_ROG_STRIX_XG279Q_PID                   0x1919
#define AURA_ROG_STRIX_XG27W_PID                    0x1933
#define AURA_ROG_STRIX_XG32VC_PID                   0x1968
#define AURA_ROG_PG32UQ_PID                         0x19B9

/*---------------------------------------------------------*\
| Other PIDs                                                |
\*---------------------------------------------------------*/
#define AURA_TERMINAL_PID                           0x1889

template<typename Controller, typename RGBAdapter, typename DeviceName>
static DetectedControllers DetectAuraUSB(hid_device_info* info, DeviceName get_name)
{
    const unsigned int vid = info->vendor_id;
    const unsigned int pid = info->product_id;

    AuraUSBController::HIDHandle dev(hid_open_path(info->path), hid_close);

    if(!dev)
    {
        LOG_WARNING("[AsusAuraUSB] %04X:%04X HID initialization failed: could not open interface", vid, pid);
        return{};
    }

    try
    {
        std::unique_ptr<Controller> controller = std::make_unique<Controller>(std::move(dev), info->path, get_name());
        std::unique_ptr<RGBAdapter> rgb_controller = std::make_unique<RGBAdapter>(std::move(controller));

        const std::string version = rgb_controller->GetVersion();
        LOG_INFO("[AsusAuraUSB] %04X:%04X HID initialized, firmware %s, %u zones",
                 vid, pid, version.empty() ? "unavailable" : version.c_str(),
                 rgb_controller->GetZoneCount());

        DetectedControllers detected_controllers = {rgb_controller.get()};
        rgb_controller.release();
        return(detected_controllers);
    }
    catch(const std::runtime_error& ex)
    {
        LOG_WARNING("[AsusAuraUSB] %04X:%04X HID initialization failed: %s", vid, pid, ex.what());
        return{};
    }
}

DetectedControllers DetectAsusAuraUSBTerminal(hid_device_info* info, const std::string& name)
{
    return(DetectAuraUSB<AuraAddressableController, RGBController_AuraUSB>(info, [&name]() { return(name); }));
}

DetectedControllers DetectAsusAuraUSBAddressable(hid_device_info* info, const std::string& /*name*/)
{
    return(DetectAuraUSB<AuraAddressableController, RGBController_AuraUSB>(info, []()
    {
        DMIInfo dmi;
        return("ASUS " + dmi.getMainboard() + " Addressable");
    }));
}

DetectedControllers DetectAsusAuraUSBMotherboards(hid_device_info* info, const std::string& /*name*/)
{
    return(DetectAuraUSB<AuraMainboardController, RGBController_AuraMainboard>(info, []()
    {
        DMIInfo dmi;
        return("ASUS " + dmi.getMainboard());
    }));
}

DetectedControllers DetectAsusAuraUSBLiquidCoolers(hid_device_info* info, const std::string& name)
{
    /*-----------------------------------------------------*\
    | The ROG Strix LC III uses the mainboard protocol      |
    \*-----------------------------------------------------*/
    return(DetectAuraUSB<AuraMainboardController, RGBController_AuraMainboard>(info, [&name]() { return(name); }));
}

/*---------------------------------------------------------*\
|  MOTHERBOARDS                                             |
\*---------------------------------------------------------*/
REGISTER_HID_DETECTOR   ("ASUS Aura Addressable",   DetectAsusAuraUSBAddressable,   AURA_USB_VID, AURA_ADDRESSABLE_1_PID);
REGISTER_HID_DETECTOR   ("ASUS Aura Addressable",   DetectAsusAuraUSBAddressable,   AURA_USB_VID, AURA_ADDRESSABLE_2_PID);
REGISTER_HID_DETECTOR   ("ASUS Aura Addressable",   DetectAsusAuraUSBAddressable,   AURA_USB_VID, AURA_ADDRESSABLE_3_PID);
REGISTER_HID_DETECTOR   ("ASUS Aura Addressable",   DetectAsusAuraUSBAddressable,   AURA_USB_VID, AURA_ADDRESSABLE_4_PID);
REGISTER_HID_DETECTOR   ("ASUS ROG Strix LC III",   DetectAsusAuraUSBLiquidCoolers, AURA_USB_VID, AURA_LIQUID_COOLER_1_PID);
REGISTER_HID_DETECTOR   ("ASUS Aura Motherboard",   DetectAsusAuraUSBMotherboards,  AURA_USB_VID, AURA_MOTHERBOARD_1_PID);
REGISTER_HID_DETECTOR   ("ASUS Aura Motherboard",   DetectAsusAuraUSBMotherboards,  AURA_USB_VID, AURA_MOTHERBOARD_2_PID);
REGISTER_HID_DETECTOR_PU("ASUS Aura Motherboard",   DetectAsusAuraUSBMotherboards,  AURA_USB_VID, AURA_MOTHERBOARD_3_PID,   0xFF72, 0x00A1);
REGISTER_HID_DETECTOR   ("ASUS Aura Motherboard",   DetectAsusAuraUSBMotherboards,  AURA_USB_VID, AURA_MOTHERBOARD_4_PID);
REGISTER_HID_DETECTOR   ("ASUS Aura Motherboard",   DetectAsusAuraUSBMotherboards,  AURA_USB_VID, AURA_MOTHERBOARD_5_PID);

/*---------------------------------------------------------*\
|  OTHER                                                    |
\*---------------------------------------------------------*/
REGISTER_HID_DETECTOR    ("ASUS ROG AURA Terminal", DetectAsusAuraUSBTerminal,      AURA_USB_VID, AURA_TERMINAL_PID);
