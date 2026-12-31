/*---------------------------------------------------------*\
| AsusAuraUSBControllerDetect.h                             |
|                                                           |
|   Shared Aura USB detector initialization                  |
|                                                           |
|   OpenRGB B660-F fork contributors           31 Dec 2026  |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <stdexcept>
#include <utility>
#include "AsusAuraUSBController.h"
#include "DetectionManager.h"

template<typename Controller, typename RGBAdapter, typename DeviceName, typename... AdapterArgs>
static DetectedControllers DetectAuraUSB(hid_device_info* info, DeviceName get_name, AdapterArgs... adapter_args)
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
        const std::string version = controller->GetDeviceVersion();
        std::unique_ptr<RGBAdapter> rgb_controller = std::make_unique<RGBAdapter>(std::move(controller), adapter_args...);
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
