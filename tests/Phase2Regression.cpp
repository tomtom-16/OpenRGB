/*---------------------------------------------------------*\
| Phase2Regression.cpp                                      |
|                                                           |
|   Aura USB and zone editor regression tests                |
|                                                           |
|   OpenRGB B660-F fork contributors           31 Dec 2026  |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <fstream>
#include <future>
#ifndef _WIN32
#include <csignal>
#include <sys/resource.h>
#endif
#include <chrono>
#include <thread>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <QApplication>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QImage>
#include <QPointer>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QStringList>
#include <QTabBar>
#include <QTabWidget>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTranslator>
#include <QTreeWidget>
#ifdef _WIN32
#include <qt_windows.h>
#endif
#include "AsusAuraMainboardController.h"
#include "DetectionManager.h"
#include "DeviceView.h"
#include "LogManager.h"
#include "NetworkProtocol.h"
#include "NetworkClient.h"
#include "NetworkServer.h"
#include "OpenRGBDeviceEditorDialog.h"
#include "OpenRGBDevicePage.h"
#include "OpenRGBDialog.h"
#include "OpenRGBPluginContainer.h"
#include "OpenRGBZoneEditorDialog.h"
#include "OpenRGBServerInfoPage.h"
#include "ProfileManager.h"
#include "ResourceManager.h"
#include "RGBController_AsusAuraMainboard.h"
#include "RGBController_Dummy.h"
#include "TabLabel.h"

#ifdef _MACOSX_X86_X64
#include "macUSPCIOAccess.h"
io_connect_t macUSPCIO_driver_connection;
#endif

enum class Fault
{
    None,
    Open,
    ConfigWrite,
    ConfigRead,
    ConfigTimeout,
    ConfigShort,
    ConfigID,
    InvalidTopology,
    NoFirmware,
    ShortChannelInfo,
    Gen1Write,
    DirectSetupWrite,
};

struct hid_device_
{
    Fault fault;
    bool fixed_zone;
    unsigned char command = 0;
    unsigned char selected_channel = 0;
};

static Fault next_fault = Fault::None;
static int opened = 0;
static int closed = 0;
static std::mutex report_mutex;
static std::vector<std::array<unsigned char, 65>> direct_reports;

extern "C" hid_device* hid_open_path(const char*)
{
    if(next_fault == Fault::Open)
    {
        return(nullptr);
    }

    opened++;
    return(new hid_device{next_fault, true});
}

extern "C" void hid_close(hid_device* dev)
{
    closed++;
    delete dev;
}

extern "C" int hid_get_serial_number_string(hid_device*, wchar_t* serial, size_t length)
{
    const wchar_t value[] = L"phase2-simulation";
    if(length < sizeof(value) / sizeof(value[0]))
    {
        return(-1);
    }

    std::wmemcpy(serial, value, sizeof(value) / sizeof(value[0]));
    return(0);
}

extern "C" int hid_write(hid_device* dev, const unsigned char* report, size_t length)
{
    if(length != 65)
    {
        return(-1);
    }

    dev->command = report[1];
    if(dev->command == AURA_MAINBOARD_SELECT_CHANNEL_INFO)
    {
        dev->selected_channel = report[2];
    }

    if((dev->fault == Fault::ConfigWrite && dev->command == AURA_REQUEST_CONFIG_TABLE)
    || (dev->fault == Fault::Gen1Write && dev->command == 0x52)
    || (dev->fault == Fault::DirectSetupWrite && dev->command == AURA_MAINBOARD_CONTROL_MODE_EFFECT))
    {
        return(4);
    }

    if(dev->command == AURA_CONTROL_MODE_DIRECT)
    {
        std::array<unsigned char, 65> copy;
        std::copy_n(report, copy.size(), copy.begin());
        std::lock_guard<std::mutex> lock(report_mutex);
        direct_reports.push_back(copy);
    }

    return((int)length);
}

extern "C" int hid_read_timeout(hid_device* dev, unsigned char* report, size_t length, int timeout)
{
    if(timeout == 10)
    {
        return(0);
    }

    if(length != 65)
    {
        return(-1);
    }

    std::memset(report, 0, length);
    report[0] = 0xEC;
    switch(dev->command)
    {
    case AURA_REQUEST_FIRMWARE_VERSION:
        if(dev->fault == Fault::NoFirmware)
        {
            return(0);
        }

        report[1] = 0x02;
        std::memcpy(&report[2], "AULA3-AR32-123456", 16);
        return(65);

    case AURA_REQUEST_CONFIG_TABLE:
        if(dev->fault == Fault::ConfigRead)
        {
            return(-1);
        }

        if(dev->fault == Fault::ConfigTimeout)
        {
            return(0);
        }

        report[1] = dev->fault == Fault::ConfigID ? 0x31 : 0x30;
        report[4 + 0x02] = dev->fault == Fault::InvalidTopology ? 255 : 3;
        report[4 + 0x1B] = dev->fixed_zone ? 2 : 0;
        report[4 + 0x1D] = dev->fixed_zone ? 1 : 0;
        return(dev->fault == Fault::ConfigShort ? 63 : 64);

    case AURA_MAINBOARD_REQUEST_CHANNEL_INFO:
        report[1] = AURA_MAINBOARD_SELECT_CHANNEL_INFO;
        report[2] = dev->selected_channel;
        report[5] = 20;
        if(dev->selected_channel < 3)
        {
            report[3] = AURA_CHANNEL_TYPE_ADDRESSABLE | (2 - dev->selected_channel);
        }
        else if(dev->fixed_zone && dev->selected_channel == 3)
        {
            report[3] = AURA_CHANNEL_TYPE_FIXED;
        }

        return(dev->fault == Fault::ShortChannelInfo ? 3 : 6);

    default:
        return(0);
    }
}

DetectedControllers DetectAsusAuraUSBTerminal(hid_device_info* info, const std::string& name);
DetectedControllers DetectAsusAuraUSBAddressable(hid_device_info* info, const std::string& name);
DetectedControllers DetectAsusAuraUSBMotherboards(hid_device_info* info, const std::string& name);
DetectedControllers DetectAsusAuraUSBLiquidCoolers(hid_device_info* info, const std::string& name);
DetectedControllers DetectAsusAuraUSBRyuoAIO(hid_device_info* info, const std::string& name);
DetectedControllers DetectAsusAuraUSBROGStrixLC(hid_device_info* info, const std::string& name);

static void Require(bool condition, const char* message)
{
    if(!condition)
    {
        throw std::runtime_error(message);
    }
}

static std::unique_ptr<RGBController_AuraMainboard> MakeBoard(bool fixed_zone, bool target = true)
{
    opened++;
    AuraUSBController::HIDHandle handle(new hid_device{next_fault, fixed_zone}, hid_close);
    const char* name = target ? "ASUS ROG STRIX B660-F GAMING WIFI" : "ASUS Other Aura Mainboard";
    std::unique_ptr<AuraMainboardController> transport =
        std::make_unique<AuraMainboardController>(std::move(handle), "phase2-test", name);
    return(std::make_unique<RGBController_AuraMainboard>(std::move(transport), AURA_MOTHERBOARD_3_PID));
}

static int FindMode(RGBController& controller, const char* name)
{
    for(unsigned int mode = 0; mode < controller.GetModeCount(); mode++)
    {
        if(controller.GetModeName(mode) == name)
        {
            return(mode);
        }
    }

    throw std::runtime_error("Mode missing");
}

static void FlushEvents()
{
    QApplication::processEvents();
    QApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

static void TestHIDInitialization()
{
    hid_device_info info = {};
    char path[] = "phase2-test";
    info.path = path;
    info.vendor_id = 0x0B05;
    info.product_id = AURA_MOTHERBOARD_3_PID;
    info.usage_page = 0xFF72;
    info.usage = 0x00A1;

    BasicHIDBlock filter = {};
    filter.vid = info.vendor_id;
    filter.pid = info.product_id;
    filter.usage_page = info.usage_page;
    filter.usage = info.usage;
    filter.interface = HID_INTERFACE_ANY;
    filter.bus = HID_BUS_ANY;
    Require(filter.compare(&info), "D1 expected HID collection accepted");
    info.usage = 0;
    Require(!filter.compare(&info), "D1 unexpected HID collection rejected");
    info.usage = 0x00A1;

    const HIDDeviceDetectorFunction detectors[] = {DetectAsusAuraUSBTerminal, DetectAsusAuraUSBAddressable,
                                                  DetectAsusAuraUSBMotherboards, DetectAsusAuraUSBLiquidCoolers};
    const Fault failed_config[] = {Fault::Open, Fault::ConfigWrite, Fault::ConfigRead,
                                   Fault::ConfigTimeout, Fault::ConfigShort, Fault::ConfigID, Fault::InvalidTopology};

    for(const HIDDeviceDetectorFunction& detect : detectors)
    {
        for(Fault fault : failed_config)
        {
            next_fault = fault;
            int closes_before = closed;
            Require(detect(&info, "Phase 2 mock").empty(), "D1 failed device must not be registered");
            Require(closed - closes_before == (fault == Fault::Open ? 0 : 1), "D1 exactly one close per opened handle");
        }

        for(Fault fault : {Fault::None, Fault::NoFirmware})
        {
            next_fault = fault;
            DetectedControllers detected = detect(&info, "Phase 2 mock");
            Require(detected.size() == 1, "D1 retry or optional firmware read");
            std::unique_ptr<RGBController> controller(detected.front());
            Require(controller->GetVersion().size() == (fault == Fault::None ? 16 : 0), "D1 bounded firmware string");
        }
    }

    for(const HIDDeviceDetectorFunction& detect : {HIDDeviceDetectorFunction(DetectAsusAuraUSBRyuoAIO),
                                                    HIDDeviceDetectorFunction(DetectAsusAuraUSBROGStrixLC)})
    {
        next_fault = Fault::ConfigShort;
        int closes_before = closed;
        Require(detect(&info, "Phase 2 older AIO").empty() && closed == closes_before + 1,
                "D1/X1 older Aura cooler releases handle after short reply");
        next_fault = Fault::None;
        DetectedControllers detected = detect(&info, "Phase 2 older AIO");
        Require(detected.size() == 1, "X1 older Aura cooler can still initialize");
        std::unique_ptr<RGBController> controller(detected.front());
        Require(controller->GetZoneCount() == 1, "X1 older Aura cooler retains its fixed zone");
    }

    for(Fault fault : {Fault::Gen1Write, Fault::DirectSetupWrite})
    {
        next_fault = fault;
        Require(DetectAsusAuraUSBMotherboards(&info, "").empty(), "D1 required setup failure must not be registered");
    }

    next_fault = Fault::None;
    {
        AuraMainboardController mapped(AuraUSBController::HIDHandle(hid_open_path(path), hid_close), path, "Mock");
        Require(mapped.GetAuraDevices().size() == 4 && mapped.GetAuraDevices()[0].effect_channel == 3
                && mapped.GetAuraDevices()[1].effect_channel == 2, "D2 reported effect channel mapping");
    }

    next_fault = Fault::ShortChannelInfo;
    {
        AuraMainboardController fallback(AuraUSBController::HIDHandle(hid_open_path(path), hid_close), path, "Mock");
        Require(fallback.GetAuraDevices()[0].effect_channel == 3 && fallback.GetAuraDevices()[1].effect_channel == 0,
                "D2 AULA3 fallback after short channel description");
    }

    Require(opened == closed, "D1 all opened handles closed");
    next_fault = Fault::None;
}

static void TestSizesAndPersistence()
{
    std::unique_ptr<RGBController_AuraMainboard> board = MakeBoard(false);
    Require(board->GetZoneCount() == 3, "C1 simulated board exposes three independent ARGB zones");
    board->ResizeZone(0, 249);
    board->ResizeZone(1, 250);
    Require(board->GetZoneSizeLimit(2) == 1, "C2 remaining one LED at total 499");
    board->ResizeZone(2, 2);
    Require(board->GetZoneLEDsCount(2) == 0, "C2 total 501 rejected");
    board->ResizeZone(2, 1);
    board->ResizeZone(0, -1);
    board->ResizeZone(-1, 10);
    board->ConfigureZone(17, {});
    Require(board->GetZoneLEDsCount(0) == 249 && board->GetLEDCount() == 500, "C2 total 500 and invalid requests");
    board->SetAllZoneColors(1, ToRGBColor(0, 1, 0));
    board->ResizeZone(0, 200);
    Require(board->GetColor(board->GetZoneStartIndex(1)) == ToRGBColor(0, 1, 0), "C1 preserve other zone colors after its offset shifts");
    board->ResizeZone(2, 0);
    Require(board->GetZoneFlags(2) & ZONE_FLAG_MANUALLY_CONFIGURED_SIZE, "C1 explicit zero remains configured");

    ResourceManager* manager = ResourceManager::get();
    ProfileManager* profiles = manager->GetProfileManager();
    manager->GetRGBControllers().push_back(board.get());
    bool saved = profiles->SaveConfiguration();
    manager->GetRGBControllers().pop_back();
    Require(saved, "C1 save Configuration.json");

    std::unique_ptr<RGBController_AuraMainboard> recreated = MakeBoard(false);
    recreated->ResizeZone(2, 500);
    Require(profiles->LoadControllerConfiguration(recreated.get()), "C1 reload saved configuration");
    Require(recreated->GetZoneLEDsCount(0) == 200 && recreated->GetZoneLEDsCount(1) == 250
            && recreated->GetZoneLEDsCount(2) == 0
            && (recreated->GetZoneFlags(2) & ZONE_FLAG_MANUALLY_CONFIGURED_SIZE), "C2 apply reductions before growth");

    std::vector<RGBController*> invalid_configuration = profiles->GetControllerListFromSavedConfiguration();
    Require(invalid_configuration.size() == 1, "C2 load one configuration snapshot");
    invalid_configuration.front()->ResizeZone(0, 499);
    bool invalid_loaded = profiles->LoadControllerFromListWithOptions(invalid_configuration, recreated.get(), true, false);
    for(RGBController* snapshot : invalid_configuration)
    {
        delete snapshot;
    }
    Require(!invalid_loaded && recreated->GetZoneLEDsCount(0) == 200 && recreated->GetZoneLEDsCount(1) == 250,
            "C2 oversized saved configuration rejected without partial changes");

    std::unique_ptr<RGBController_AuraMainboard> other = MakeBoard(false, false);
    other->ResizeZone(0, 400);
    other->ResizeZone(1, 400);
    Require(other->GetLEDCount() == 800, "X1 shared limit applies to the B660-F only");

    board->ResizeZone(0, 20);
    board->ResizeZone(1, 21);
    board->ResizeZone(2, 1);
    board->SetActiveMode(FindMode(*board, "Direct"));
    board->SetAllZoneColors(0, ToRGBColor(10, 0, 0));
    board->SetAllZoneColors(1, ToRGBColor(0, 20, 0));
    board->SetAllZoneColors(2, ToRGBColor(0, 0, 30));
    board->WaitForDeviceUpdate();

    {
        std::lock_guard<std::mutex> lock(report_mutex);
        direct_reports.clear();
    }

    board->UpdateLEDs();
    board->WaitForDeviceUpdate();

    {
        std::lock_guard<std::mutex> lock(report_mutex);
        Require(direct_reports.size() == 4, "R1 packet count for 20, 21 and 1 LEDs");
        Require(direct_reports[0][2] == 0x80 && direct_reports[0][4] == 20 && direct_reports[0][5] == 10,
                "R1 first zone color and final packet");
        Require(direct_reports[1][2] == 1 && direct_reports[1][6] == 20
                && direct_reports[2][2] == 0x81 && direct_reports[2][3] == 20 && direct_reports[2][4] == 1,
                "R1 second zone split and application at LED 20");
        Require(direct_reports[3][2] == 0x82 && direct_reports[3][7] == 30, "R1 third zone is independent");
    }

    board->ResizeZone(1, 0);
    board->ResizeZone(2, 0);

    for(int count : {0, 1, 20, 21, 255, 256, 257, 261, 500})
    {
        board->ResizeZone(0, count);
        {
            std::lock_guard<std::mutex> lock(report_mutex);
            direct_reports.clear();
        }

        board->UpdateLEDs();
        board->WaitForDeviceUpdate();

        std::lock_guard<std::mutex> lock(report_mutex);
        unsigned int expected_reports = (count + LEDS_PER_PACKET - 1) / LEDS_PER_PACKET;
        Require(direct_reports.size() == expected_reports, "R1 expected packet count at transfer boundaries");

        for(unsigned int idx = 0; idx < expected_reports; idx++)
        {
            unsigned int start = idx * LEDS_PER_PACKET;
            unsigned int packet_leds = std::min((unsigned int)count - start, (unsigned int)LEDS_PER_PACKET);
            unsigned int flags = idx + 1 == expected_reports ? AURA_DIRECT_CMD_APPLY : 0;
            if(start >= 256)
            {
                flags |= AURA_DIRECT_CMD_8BIT_OVERFLOW;
            }

            Require(direct_reports[idx][2] == flags && direct_reports[idx][3] == (start % 256)
                    && direct_reports[idx][4] == packet_leds, "R1 offset, size and flags encoded correctly");
        }
    }

    for(unsigned int protocol : {5U, (unsigned int)OPENRGB_SDK_PROTOCOL_VERSION})
    {
        std::vector<unsigned char> data(RGBController::GetDeviceDescriptionSize(board.get(), protocol));
        Require(RGBController::GetDeviceDescriptionData(data.data(), board.get(), protocol) == data.data() + data.size(),
                "X1 SDK device description fits buffer");
        RGBController_Dummy snapshot;
        Require(RGBController::SetDeviceDescription(data.data(), data.size(), &snapshot, protocol)
                && snapshot.GetZoneCount() == 3 && snapshot.GetZoneLEDsCount(0) == 500,
                "X1 SDK protocols 5/6 serialize resized topology");
    }

}

class ConfigurableTestDevice : public RGBController_Dummy
{
public:
    ConfigurableTestDevice()
    {
        name = "Configurable test device";
        flags = CONTROLLER_FLAG_MANUALLY_CONFIGURABLE_NAME;

        mode direct = {};
        direct.name = "Direct";
        direct.color_mode = MODE_COLORS_PER_LED;
        direct.flags = MODE_FLAG_HAS_PER_LED_COLOR;
        modes.push_back(direct);

        mode off = {};
        off.name = "Off";
        off.color_mode = MODE_COLORS_NONE;
        modes.push_back(off);
    }
};

static void TestZoneEditor()
{
    std::unique_ptr<RGBController_AuraMainboard> board = MakeBoard(true);
    std::unique_ptr<OpenRGBDevicePage> page = std::make_unique<OpenRGBDevicePage>(board.get());
    QComboBox* mode = page->findChild<QComboBox*>("ModeBox");
    QComboBox* zone = page->findChild<QComboBox*>("ZoneBox");
    QPushButton* edit = page->findChild<QPushButton*>("EditButton");
    Require(mode && zone && edit, "Q1 page widgets are available");

    zone->setCurrentIndex(1);
    Require(!edit->isEnabled(), "Q1 fixed zone is not editable");
    QMetaObject::invokeMethod(page.get(), "on_EditButton_clicked", Qt::DirectConnection);
    Require(!page->findChild<OpenRGBZoneEditorDialog*>(), "Q1 direct invocation refuses fixed zone");

    for(const char* mode_name : {"Direct", "Static", "Off", "Direct"})
    {
        zone->setCurrentIndex(0);
        mode->setCurrentIndex(mode->findText(mode_name));
        FlushEvents();
        zone->setCurrentIndex(2);
        Require(mode->currentText() == mode_name, "Q1 selected zone displays the current global mode");
        Require(edit->isEnabled(), "Q1 configurable empty zone is editable in each mode");
        edit->click();
        OpenRGBZoneEditorDialog* dialog = page->findChild<OpenRGBZoneEditorDialog*>();
        Require(dialog && dialog->isVisible() && !edit->isEnabled(), "Q2 one dialog for the selected zone");
        Require(dialog->windowTitle().contains("Header 1"), "Q2 editor opens intended zone");
        dialog->reject();
        FlushEvents();
    }

    zone->setCurrentIndex(3);
    edit->click();
    OpenRGBZoneEditorDialog* dialog = page->findChild<OpenRGBZoneEditorDialog*>();
    Require(dialog && dialog->windowTitle().contains("Header 2"), "Q1 selecting another zone opens its editor");
    dialog->findChild<QSpinBox*>("SpinBoxZoneSize")->setValue(12);
    dialog->accept();
    FlushEvents();
    Require(board->GetZoneLEDsCount(2) == 12 && zone->currentIndex() == 3, "Q2 acceptance updates sizes and keeps selection");

    segment test_segment = {};
    test_segment.name = "Phase 2 segment";
    test_segment.leds_count = 1;
    test_segment.type = ZONE_TYPE_LINEAR;
    board->AddSegment(2, test_segment);
    FlushEvents();
    int segment_index = zone->findText("    Phase 2 segment");
    Require(segment_index >= 0, "Q2 new segment appears in zone selection");
    zone->setCurrentIndex(segment_index);
    Require(!edit->isEnabled(), "Q1 segment must be edited through its zone");
    zone->setCurrentIndex(3);

    ProfileManager* profiles = ResourceManager::get()->GetProfileManager();
    board->SetActiveMode(FindMode(*board, "Static"));
    Require(profiles->SaveProfileCustom("phase2", {board.get()}, 0, false, {}), "Q1 save static profile");
    std::vector<RGBController*> loaded = profiles->GetControllerListFromProfileName("phase2");
    board->SetActiveMode(FindMode(*board, "Direct"));
    Require(profiles->LoadControllerFromListWithOptions(loaded, board.get(), false, true), "Q1 load profile mode");
    for(RGBController* snapshot : loaded)
    {
        delete snapshot;
    }
    FlushEvents();
    Require(mode->currentText() == "Static" && edit->isEnabled(), "Q1 loaded hardware mode updates editor eligibility");

    edit->click();
    QPointer<OpenRGBZoneEditorDialog> old_dialog = page->findChild<OpenRGBZoneEditorDialog*>();
    Require(old_dialog, "Q3 editor is open before topology change");
    board->ResizeZone(1, 1);
    FlushEvents();
    Require(!old_dialog, "Q3 editor closes when topology is changed externally");

    edit->click();
    old_dialog = page->findChild<OpenRGBZoneEditorDialog*>();
    Require(old_dialog, "Q3 editor is open before device removal");
    page.reset();
    board.reset();
    FlushEvents();
    Require(!old_dialog, "Q3 deleting device page destroys editor before controller");

    board = MakeBoard(true);
    page = std::make_unique<OpenRGBDevicePage>(board.get());
    zone = page->findChild<QComboBox*>("ZoneBox");
    edit = page->findChild<QPushButton*>("EditButton");
    zone->setCurrentIndex(4);
    edit->click();
    Require(page->findChild<OpenRGBZoneEditorDialog*>(), "Q3 rebuilt device page has working editor");

    RGBController_Dummy other;
    OpenRGBDevicePage other_page(&other);
    Require(!other_page.findChild<QPushButton*>("EditButton")->isEnabled(), "X1 other device with no capabilities stays disabled");

    ConfigurableTestDevice configurable;
    std::unique_ptr<OpenRGBDevicePage> configurable_page = std::make_unique<OpenRGBDevicePage>(&configurable);
    QPushButton* device_edit = configurable_page->findChild<QPushButton*>("EditButton");
    QComboBox* device_mode = configurable_page->findChild<QComboBox*>("ModeBox");
    Require(device_edit->isEnabled() && device_edit->text() == "Edit Device", "Q1 whole device can be edited in Direct");
    device_mode->setCurrentIndex(1);
    Require(!device_edit->isEnabled(), "Q1 whole-device mode restriction remains active");
    device_mode->setCurrentIndex(0);
    device_edit->click();
    QPointer<OpenRGBDeviceEditorDialog> device_dialog = configurable_page->findChild<OpenRGBDeviceEditorDialog*>();
    Require(device_dialog, "Q3 device editor opened");
    configurable_page.reset();
    Require(!device_dialog, "Q3 device editor closes on removal");
}

static QRect RenderedColorBounds(DeviceView& view, QRgb color)
{
    QImage image = view.grab().toImage().convertToFormat(QImage::Format_RGB32);
    QRect bounds;
    for(int y = 0; y < image.height(); y++)
    {
        const QRgb* row = reinterpret_cast<const QRgb*>(image.constScanLine(y));
        for(int x = 0; x < image.width(); x++)
        {
            if(row[x] == color)
            {
                bounds = bounds.united(QRect(x, y, 1, 1));
            }
        }
    }
    return(bounds);
}

static bool RendersColor(DeviceView& view, QRgb color)
{
    return !RenderedColorBounds(view, color).isEmpty();
}

class LEDViewTestDevice : public RGBController_Dummy
{
public:
    LEDViewTestDevice()
    {
        name = "LED view test device";

        zone first_zone;
        first_zone.name = "Test zone";
        first_zone.type = ZONE_TYPE_SINGLE;
        first_zone.leds_count = 1;
        zones.push_back(first_zone);
        leds.resize(1);
        leds[0].name = "Test LED";
        SetupColors();

        mode selectable = {};
        selectable.name = "Selectable color type";
        selectable.flags = MODE_FLAG_HAS_PER_LED_COLOR | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
        selectable.color_mode = MODE_COLORS_PER_LED;
        selectable.colors_min = 1;
        selectable.colors_max = 1;
        selectable.colors.resize(1);
        modes.push_back(selectable);
    }
};

static void TestLEDViewColorType()
{
    LEDViewTestDevice device;
    OpenRGBDevicePage page(&device);
    page.SetDeviceViewRequested(true);
    page.show();
    FlushEvents();

    auto* view = page.findChild<DeviceView*>();
    auto* mode_specific = page.findChild<QRadioButton*>("ModeSpecificCheck");
    auto* per_led = page.findChild<QRadioButton*>("PerLEDCheck");
    Require(view && view->isVisible() && mode_specific && per_led, "L3 mixed-capability mode starts with per-LED colors");

    mode_specific->click();
    FlushEvents();
    Require(!view->isVisible(), "L3 enabling mode-specific colors hides a previously visible view");
    page.SetDeviceViewRequested(false);
    page.SetDeviceViewRequested(true);
    Require(!view->isVisible(), "L3 a mode capability alone cannot open the view");

    per_led->click();
    FlushEvents();
    Require(view->isVisible(), "L3 switching the color type back restores the requested view");
}

static void TestLEDViewMatrixSegment()
{
    auto board = MakeBoard(false);
    board->ResizeZone(0, 20);
    board->ResizeZone(2, 1);
    board->SetColor(20, ToRGBColor(17, 137, 219));

    OpenRGBDevicePage page(board.get());
    page.SetDeviceViewRequested(true);
    page.resize(900, 600);
    page.show();
    FlushEvents();

    auto* view = page.findChild<DeviceView*>();
    constexpr QRgb color = qRgb(17, 137, 219);
    QRect before = RenderedColorBounds(*view, color);
    Require(view->isVisible() && !before.isEmpty(), "L6 unsegmented last zone draws its LED");

    segment matrix;
    matrix.name = "Single matrix segment";
    matrix.type = ZONE_TYPE_MATRIX;
    matrix.leds_count = 1;
    unsigned int map[] = {0};
    matrix.matrix_map.Set(1, 1, map);
    board->AddSegment(2, matrix);
    FlushEvents();
    QRect segmented = RenderedColorBounds(*view, color);
    Require(!segmented.isEmpty() && std::abs(segmented.center().x() - before.center().x()) <= 2,
            "L6 matrix segment in the last zone stays centered");

    board->ClearSegments(2);
    FlushEvents();
    Require(RenderedColorBounds(*view, color) == before,
            "L6 clearing segments rebuilds the original layout at the same LED count");
}

static void TestLEDView()
{
    ResourceManager* resources = ResourceManager::get();
    SettingsManager* settings = resources->GetSettingsManager();
    const json previous_settings = settings->GetSettings("UserInterface");
    json ui_settings = previous_settings;
    ui_settings["show_led_view"] = false;
    ui_settings["run_zone_checks"] = false;
    ui_settings["hide_empty_zones"] = true;
    settings->SetSettings("UserInterface", ui_settings);

    auto board = MakeBoard(false);
    auto other = MakeBoard(true, false);
    std::vector<RGBController*>& devices = resources->GetRGBControllers();
    Require(devices.empty(), "L1 isolated device list");
    devices = {board.get(), other.get()};

    unsigned int failures = 0;
    auto check = [&failures](bool condition, const char* message)
    {
        if(!condition)
        {
            std::fprintf(stderr, "LED view: %s\n", message);
            failures++;
        }
    };

    {
        OpenRGBDialog window;
        window.resize(980, 740);
        window.show();
        FlushEvents();
        auto* tabs = window.findChild<QTabWidget*>("DevicesTabBar");
        auto* toggle = window.findChild<QPushButton*>("ButtonToggleDeviceView");
        Require(tabs && toggle && tabs->count() == 2, "L1 main window and simulator tabs");
        auto* page = qobject_cast<OpenRGBDevicePage*>(tabs->widget(0));
        auto* other_page = qobject_cast<OpenRGBDevicePage*>(tabs->widget(1));
        Require(page && other_page && page->GetController() == board.get(), "L1 selected simulator page");
        auto* zone = page->findChild<QComboBox*>("ZoneBox");
        auto* mode = page->findChild<QComboBox*>("ModeBox");
        auto* edit = page->findChild<QPushButton*>("EditButton");
        auto* view = page->findChild<DeviceView*>("DeviceViewBox");
        Require(zone && mode && edit && view, "L1 LED view controls");
        auto expect = [&](bool visible, const char* message, bool available = true)
        {
            FlushEvents();
            check(view->isVisible() == visible && toggle->isChecked() == visible
                  && toggle->isEnabled() == available, message);
        };

        expect(false, "L2 zero LEDs disables the toggle", false);
        zone->setCurrentIndex(1);
        expect(false, "L2 selecting an empty zone leaves the canvas hidden", false);
        edit->click();
        auto* editor = page->findChild<OpenRGBZoneEditorDialog*>();
        Require(editor && editor->isVisible(), "L2 zero LED zone still opens its editor");
        editor->findChild<QSpinBox*>("SpinBoxZoneSize")->setValue(3);
        editor->accept();
        expect(false, "L2 first resize enables the toggle");
        constexpr QRgb first_color = qRgb(17, 137, 219);
        constexpr QRgb second_color = qRgb(219, 86, 17);
        board->SetAllColors(ToRGBColor(17, 137, 219));
        toggle->click();
        expect(true, "L1 first click opens the view and checks the toggle");
        check(RendersColor(*view, first_color), "L1 first render uses controller colors");

        zone->setCurrentIndex(2);
        expect(true, "L1 selecting an empty zone keeps the populated device visible");
        toggle->click();
        expect(false, "L1 second click hides the view");
        zone->setCurrentIndex(1);
        expect(false, "L1 zone changes preserve a hidden view");
        for(int click = 0; click < 7; click++)
        {
            toggle->click();
        }
        expect(true, "L1 rapid clicks preserve toggle parity");

        for(const char* mode_name : {"Static", "Off", "Direct"})
        {
            zone->setCurrentIndex(0);
            mode->setCurrentIndex(mode->findText(mode_name));
            const bool direct = QString(mode_name) == "Direct";
            expect(direct, "L3 hardware modes suspend display and Direct restores it", direct);
            zone->setCurrentIndex(1);
            check(edit->isEnabled(), "L3 Edit Zone stays enabled in all three modes");
        }

        board->ResizeZone(0, 0);
        expect(false, "L2 resizing the last populated zone to zero hides the canvas", false);
        board->ResizeZone(0, 24);
        board->SetAllColors(ToRGBColor(219, 86, 17));
        board->UpdateLEDs();
        expect(true, "L2 resizing back restores the requested canvas");
        window.resize(640, 520);
        FlushEvents();
        check(view->width() > 0 && view->height() > 0 && RendersColor(*view, second_color),
              "L2 resized window renders the rebuilt view in the updated color");

        ProfileManager* profiles = resources->GetProfileManager();
        board->SetActiveMode(FindMode(*board, "Static"));
        Require(profiles->SaveProfileCustom("led-view-static", {board.get()}, 0, false, {}), "L3 save Static profile");
        std::vector<RGBController*> snapshots = profiles->GetControllerListFromProfileName("led-view-static");
        board->SetActiveMode(FindMode(*board, "Direct"));
        bool loaded = profiles->LoadControllerFromListWithOptions(snapshots, board.get(), false, true);
        for(RGBController* snapshot : snapshots)
        {
            delete snapshot;
        }
        Require(loaded, "L3 apply Static profile");
        expect(false, "L3 Static profile hides the canvas", false);
        mode->setCurrentIndex(mode->findText("Direct"));
        expect(true, "L3 Direct restores the view after profile load");

        tabs->setCurrentWidget(other_page);
        FlushEvents();
        check(other_page->findChild<DeviceView*>()->isVisible(), "L4 requested view follows device changes");

        auto* plugin_page = new OpenRGBPluginContainer(new QWidget, &window);
        int plugin_index = tabs->addTab(plugin_page, "");
        tabs->tabBar()->setTabButton(plugin_index, QTabBar::LeftSide, new TabLabel(0, (char*)"Test plugin", (char*)"OpenRGBDialog", false));
        tabs->setCurrentWidget(plugin_page);
        FlushEvents();
        check(!toggle->isEnabled() && !toggle->isChecked(), "L4 plugin tab has no LED controls");
        tabs->setCurrentWidget(other_page);

        board->SetHidden(true);
        FlushEvents();
        toggle->click();
        board->SetHidden(false);
        FlushEvents();
        tabs->setCurrentWidget(page);
        expect(false, "L4 reopened page honors a toggle changed while its tab was closed");
        tabs->setCurrentWidget(other_page);
        toggle->click();
        tabs->setCurrentWidget(page);
        expect(true, "L4 returning to the first device restores the active view");

        QPointer<OpenRGBDevicePage> old_page = page;
        resources->SignalResourceManagerUpdate(RESOURCEMANAGER_UPDATE_REASON_DETECTION_STARTED);
        FlushEvents();
        check(!view->isVisible() && !toggle->isVisible(), "L4 scan start suspends the view");
        devices.clear();
        resources->SignalResourceManagerUpdate(RESOURCEMANAGER_UPDATE_REASON_DEVICE_LIST_UPDATED);
        Require(!old_page && tabs->count() == 1 && tabs->widget(0) == plugin_page,
                "L4 list removal destroys old device pages around the retained plugin tab");
        board.reset();
        board = MakeBoard(true);
        devices = {board.get(), other.get()};
        resources->SignalResourceManagerUpdate(RESOURCEMANAGER_UPDATE_REASON_DEVICE_LIST_UPDATED);
        page = qobject_cast<OpenRGBDevicePage*>(tabs->widget(0));
        Require(page && page->GetController() == board.get(), "L4 new controller has a new page");
        tabs->setCurrentWidget(page);
        view = page->findChild<DeviceView*>();
        check(!view->isVisible(), "L4 new pages keep rendering suspended until scan completion");
        resources->SignalResourceManagerUpdate(RESOURCEMANAGER_UPDATE_REASON_DETECTION_COMPLETE);
        expect(true, "L4 scan completion restores display on a new page");
    }

    for(bool show : {false, true})
    {
        ui_settings["show_led_view"] = show;
        settings->SetSettings("UserInterface", ui_settings);
        settings->SaveSettings();
        settings->LoadSettings(resources->GetConfigurationDirectory() / "OpenRGB.json");
        OpenRGBDialog window;
        window.show();
        FlushEvents();
        auto* tabs = window.findChild<QTabWidget*>("DevicesTabBar");
        auto* view = tabs->currentWidget()->findChild<DeviceView*>();
        auto* toggle = window.findChild<QPushButton*>("ButtonToggleDeviceView");
        check(view && view->isVisible() == show && toggle->isChecked() == show,
              "L5 window restart applies the saved default");
        if(show)
        {
            toggle->click();
            settings->SetSettings("UserInterface", ui_settings);
            FlushEvents();
            check(!view->isVisible() && !toggle->isChecked(),
                  "L5 unrelated settings refresh preserves the manual toggle");
        }
    }
    devices.clear();
    settings->SetSettings("UserInterface", previous_settings.is_object() ? previous_settings : json::object());
    Require(failures == 0, "L1–L5 LED view widget state or rendering");
}

static void TestSegmentRemoval()
{
    auto board = MakeBoard(false);
    OpenRGBZoneEditorDialog editor(board.get(), 0);
    auto* remove = editor.findChild<QPushButton*>("RemoveSegmentButton");
    Require(remove && !remove->isEnabled(), "UI-001 Remove disabled for an empty list");
    QMetaObject::invokeMethod(&editor, "on_RemoveSegmentButton_clicked");
    editor.ApplyConfiguration();
    Require(!(board->GetZoneFlags(0) & ZONE_FLAG_MANUALLY_CONFIGURED_SEGMENTS),
            "UI-001 empty list preserves the original segment flag");
    auto* group = editor.findChild<QPushButton*>("AddSegmentGroupButton");
    Require(group && group->isEnabled(), "UI-001 group creation available");
    group->click();
    Require(remove->isEnabled(), "UI-001 empty group can be removed");
    remove->click();
    editor.ApplyConfiguration();
    Require(!remove->isEnabled() && board->GetZoneSegmentCount(0) == 0
            && (board->GetZoneFlags(0) & ZONE_FLAG_MANUALLY_CONFIGURED_SEGMENTS),
            "UI-001 removing the final row records explicitly empty segments");
}

static void TestSegmentCancellation()
{
    auto board = MakeBoard(false);
    board->ResizeZone(0, 3);
    OpenRGBZoneEditorDialog editor(board.get(), 0);
    QObject::connect(&editor, &QDialog::accepted, &editor, &OpenRGBZoneEditorDialog::ApplyConfiguration);
    auto* add = editor.findChild<QPushButton*>("AddSegmentButton");
    auto* buttons = editor.findChild<QDialogButtonBox*>("ButtonBox");
    Require(add && buttons, "UI-002 segment editor controls");
    add->click();
    Require(!buttons->button(QDialogButtonBox::Ok)->isEnabled(), "UI-002 invalid segment blocks OK");
    auto* cancel = buttons->button(QDialogButtonBox::Cancel);
    Require(cancel->isEnabled(), "UI-002 cancel stays available with an invalid segment");
    bool rejected = false;
    QObject::connect(&editor, &QDialog::rejected, [&rejected]() { rejected = true; });
    editor.accept();
    Require(editor.result() != QDialog::Accepted, "UI-002 invalid segment cannot be accepted programmatically");
    cancel->click();
    Require(rejected && board->GetZoneSegmentCount(0) == 0
            && !(board->GetZoneFlags(0) & ZONE_FLAG_MANUALLY_CONFIGURED_SEGMENTS),
            "UI-002 cancellation discards the edit");
}

static void TestFrenchZoneAndSegmentTypes()
{
    QTranslator translator;
    Require(translator.load(":/i18n/OpenRGB_fr_FR.qm"), "Q2 French catalog is available");
    Require(QApplication::installTranslator(&translator), "Q2 French catalog is installed");

    auto board = MakeBoard(false);
    OpenRGBZoneEditorDialog editor(board.get(), 0);
    auto* zone_types = editor.findChild<QComboBox*>("ComboBoxZoneType");
    auto* segments = editor.findChild<QTreeWidget*>("SegmentsTreeWidget");
    auto* add = editor.findChild<QPushButton*>("AddSegmentButton");
    Require(zone_types && segments && add && add->isEnabled(), "Q2 type editor controls");
    add->click();
    auto* row = segments->topLevelItem(0);
    Require(row, "Q2 segment added");
    auto* segment_types = qobject_cast<QComboBox*>(segments->itemWidget(row, 1));

    const QStringList expected =
    {
        QStringLiteral("Unique"), QStringLiteral("Linéaire"), QStringLiteral("Matrice"),
        QStringLiteral("Linéaire en boucle"), QStringLiteral("Matrice en boucle sur X"),
        QStringLiteral("Matrice en boucle sur Y"), QStringLiteral("Segmenté")
    };
    Require(segment_types && zone_types->count() == expected.size() && segment_types->count() == expected.size(),
            "Q2 both selectors offer all zone types");
    for(int index = 0; index < zone_types->count(); index++)
    {
        Require(zone_types->itemText(index) == expected[index] && segment_types->itemText(index) == expected[index],
                "Q2 translated zone and segment types preserve their index");
    }
    Require(zone_types->currentIndex() == static_cast<int>(board->GetZoneType(0))
            && segment_types->currentIndex() == ZONE_TYPE_LINEAR,
            "Q2 both selectors retain the configured type");
}

static void TestProfileWrites()
{
    QTemporaryDir directory;
    Require(directory.isValid(), "PROFILE-001 temporary directory");
    const filesystem::path root = filesystem::u8path(directory.path().toStdString());
    ProfileManager profiles(root);

    filesystem::create_directory(root / "profiles" / "blocked.json");
    Require(!profiles.SaveProfileFromJSON({{"profile_name", "blocked"}}), "PROFILE-001 reject directory destination");
    Require(!profiles.SaveProfileCustom("blocked", {}, 0, false, {}), "PROFILE-001 propagate custom save failure");
    Require(!profiles.SaveProfile("blocked"), "PROFILE-001 propagate normal save failure");
    Require(!profiles.SaveProfileFromPlugin("blocked", "test", true), "PROFILE-001 propagate plugin save failure");
    filesystem::create_directory(root / "Configuration.json");
    Require(!profiles.SaveConfiguration(), "PROFILE-001 propagate configuration save failure");

    const json initial = {{"profile_name", "fixture"}, {"base_color", 123}};
    Require(profiles.SaveProfileFromJSON(initial), "PROFILE-001 write original fixture");
    json invalid = initial;
    invalid["invalid"] = std::string(1, char(0xff));
    Require(!profiles.SaveProfileFromJSON(invalid) && profiles.ReadProfileJSON("fixture") == initial,
            "PROFILE-001 preserve previous file on serialization failure");
    json large = initial;
    large["padding"] = std::string(16384, 'a');
#ifdef _WIN32
    // Deny deletion or replacement while the existing file is open.
    const filesystem::path destination = root / "profiles" / "fixture.json";
    HANDLE locked = CreateFileW(destination.c_str(), GENERIC_READ, FILE_SHARE_READ,
                                nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    Require(locked != INVALID_HANDLE_VALUE, "PROFILE-001 lock existing profile");
    const bool saved = profiles.SaveProfileFromJSON(large);
    CloseHandle(locked);
    Require(!saved && profiles.ReadProfileJSON("fixture") == initial,
            "PROFILE-001 failed replacement must preserve the previous JSON");
#else
    struct rlimit original_limit;
    Require(getrlimit(RLIMIT_FSIZE, &original_limit) == 0, "PROFILE-001 read file-size limit");
    struct rlimit small_limit = original_limit;
    small_limit.rlim_cur = 256;
    auto old_handler = std::signal(SIGXFSZ, SIG_IGN);
    const int limit_set = setrlimit(RLIMIT_FSIZE, &small_limit);
    const bool saved = limit_set == 0 && profiles.SaveProfileFromJSON(large);
    const int limit_reset = setrlimit(RLIMIT_FSIZE, &original_limit);
    std::signal(SIGXFSZ, old_handler);
    Require(limit_set == 0 && limit_reset == 0, "PROFILE-001 configure a short write");
    Require(!saved && profiles.ReadProfileJSON("fixture") == initial,
            "PROFILE-001 partial write must preserve the previous JSON");
#endif
    Require(profiles.SaveProfileFromJSON(large) && profiles.ReadProfileJSON("fixture") == large,
            "PROFILE-001 a subsequent atomic replacement succeeds");
    std::ofstream(root / "profiles" / "incomplete.json") << "{";
    Require(profiles.ReadProfileJSON("incomplete").empty(), "PROFILE-001 incomplete JSON is unreadable");
}

static unsigned short AvailableLoopbackPort()
{
    QTcpServer server;
    Require(server.listen(QHostAddress::LocalHost), "Loopback test ephemeral port");
    return(server.serverPort());
}

static void TestProfileSaveAcknowledgement()
{
    QTemporaryDir directory;
    Require(directory.isValid(), "PROFILE-001 temporary server directory");
    const filesystem::path root = filesystem::u8path(directory.path().toStdString());
    ProfileManager profiles(root);
    SettingsManager settings;
    settings.LoadSettings(root / "settings.json");

    const unsigned short port = AvailableLoopbackPort();
    NetworkServer server;
    server.SetHost("127.0.0.1");
    server.SetPort(port);
    server.SetProfileManager(&profiles);
    server.SetSettingsManager(&settings);
    server.StartServer();
    Require(server.GetOnline(), "PROFILE-001 loopback server started");

    NetworkClient client;
    client.SetIP("127.0.0.1");
    client.SetPort(server.GetPort());
    client.RequestLocalClient(true);
    client.StartClient();
    for(int attempt = 0; attempt < 400 && !(client.GetLocal() && client.GetSupportsProfileManagerAPI()); attempt++)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    Require(client.GetLocal() && client.GetSupportsProfileManagerAPI(), "PROFILE-001 loopback negotiated local profile API");

    const std::string profile = R"({"profile_name":"loopback"})";
    filesystem::create_directory(root / "profiles" / "loopback.json");
    filesystem::create_directory(root / "settings.json");
    Require(!client.ProfileManager_UploadProfile(profile), "PROFILE-001 client receives failed profile write");
    Require(!client.SettingsManager_SaveSettings(), "PROFILE-001 client receives failed settings write");

    filesystem::remove(root / "profiles" / "loopback.json");
    filesystem::remove(root / "settings.json");
    Require(client.ProfileManager_UploadProfile(profile) && profiles.ReadProfileJSON("loopback")["profile_name"] == "loopback",
            "PROFILE-001 client receives successful profile commit");
    Require(client.SettingsManager_SaveSettings() && filesystem::is_regular_file(root / "settings.json"),
            "PROFILE-001 client receives successful settings commit");
}

static void WriteLegacyFixture(const filesystem::path& path, RGBController* board,
                               unsigned int version = OPENRGB_SDK_PROTOCOL_VERSION)
{
    const unsigned int protocol = version == 1 ? 0 : version;
    std::vector<unsigned char> data(RGBController::GetDeviceDescriptionSize(board, protocol));
    RGBController::GetDeviceDescriptionData(data.data(), board, protocol);
    const unsigned int record_size = data.size() + sizeof(unsigned int);
    std::ofstream file(path, std::ios::binary);
    file.write("OPENRGB_PROFILE", 16);
    file.write(reinterpret_cast<const char*>(&version), sizeof(version));
    file.write(reinterpret_cast<const char*>(&record_size), sizeof(record_size));
    file.write(reinterpret_cast<const char*>(data.data()), data.size());
    Require(file.good(), "PROFILE-004 write legacy fixture");
}

static void TestProfileMigration()
{
    QTemporaryDir directory;
    Require(directory.isValid(), "PROFILE-004 temporary directory");
    const filesystem::path root = filesystem::u8path(directory.path().toStdString());
    ProfileManager profiles(root);
    auto board = MakeBoard(false);
    board->ResizeZone(0, 7);
    WriteLegacyFixture(root / "sizes.ors", board.get());
    WriteLegacyFixture(root / "fixture.orp", board.get());
    filesystem::create_directory(root / "Configuration.json");
    filesystem::create_directory(root / "profiles" / "fixture.json");
    profiles.MigrateLegacyProfiles();
    Require(filesystem::exists(root / "sizes.ors") && filesystem::exists(root / "fixture.orp"),
            "PROFILE-004 retain both sources after conversion write failure");
    filesystem::remove(root / "Configuration.json");
    filesystem::remove(root / "profiles" / "fixture.json");

    WriteLegacyFixture(root / "incomplete.orp", board.get());
    const auto full_size = filesystem::file_size(root / "incomplete.orp");
    filesystem::resize_file(root / "incomplete.orp", full_size - 1);
    profiles.MigrateLegacyProfiles();
    Require(filesystem::exists(root / "incomplete.orp")
            && !filesystem::exists(root / "profiles" / "incomplete.json"), "PROFILE-004 reject a truncated record");
    Require(filesystem::exists(root / "sizes.ors.bak") && filesystem::exists(root / "fixture.orp.bak"),
            "PROFILE-004 archive only after successful retry");
    auto restored = MakeBoard(false);
    Require(profiles.LoadControllerConfiguration(restored.get()) && restored->GetZoneLEDsCount(0) == 7,
            "PROFILE-004 restore migrated zone size");
    Require(profiles.ReadProfileJSON("fixture")["controllers"].size() == 1, "PROFILE-004 migrated profile is readable");

    WriteLegacyFixture(root / "version-one.orp", board.get(), 1);
    profiles.MigrateLegacyProfiles();
    Require(filesystem::exists(root / "version-one.orp.bak")
            && profiles.ReadProfileJSON("version-one")["controllers"].size() == 1, "PROFILE-004 version 1 uses binary protocol 0");

    const auto archive_size = filesystem::file_size(root / "fixture.orp.bak");
    std::ofstream(root / "fixture.orp", std::ios::binary) << "new source";
    profiles.MigrateLegacyProfiles();
    Require(filesystem::exists(root / "fixture.orp")
            && filesystem::file_size(root / "fixture.orp.bak") == archive_size,
            "PROFILE-004 existing JSON and archive retain priority");
}

static void TestProfileModes()
{
    auto board = MakeBoard(false);
    board->ResizeZone(0, 6);
    auto source = MakeBoard(false);
    source->ResizeZone(0, 4);
    source->SetAllZoneColors(0, ToRGBColor(4, 5, 6));
    auto* profiles = ResourceManager::get()->GetProfileManager();

    const unsigned int direct = FindMode(*board, "Direct");
    const unsigned int static_mode = FindMode(*board, "Static");
    const unsigned int off = FindMode(*board, "Off");
    auto apply = [&](const json& snapshot, bool load_configuration)
    {
        RGBController_Dummy saved;
        RGBController::SetDeviceDescriptionJSON(snapshot, &saved);
        std::vector<RGBController*> controllers = {&saved};
        Require(profiles->LoadControllerFromListWithOptions(controllers, board.get(), load_configuration, true),
                "MODE-001 matched Aura controller");
        board->WaitForDeviceUpdate();
    };

    json snapshot = RGBController::GetDeviceDescriptionJSON(source.get());
    std::swap(snapshot["modes"][direct], snapshot["modes"][static_mode]);
    snapshot["active_mode"] = static_mode;
    apply(snapshot, true);
    Require(board->GetActiveMode() == int(direct), "MODE-001 restore Direct by identity from reordered catalog");
    Require(board->GetZoneLEDsCount(0) == 4 && board->GetColor(0) == ToRGBColor(4, 5, 6),
            "MODE-001 topology and colors still restore");

    snapshot["active_mode"] = direct;
    const unsigned int brightness = board->GetModeBrightnessMin(static_mode);
    snapshot["modes"][direct]["brightness"] = brightness;
    apply(snapshot, false);
    Require(board->GetActiveMode() == int(static_mode) && board->GetModeBrightness(static_mode) == brightness,
            "MODE-001 restore reordered Static and its parameters");

    snapshot["active_mode"] = off;
    snapshot["modes"].push_back(snapshot["modes"][off]);
    snapshot["modes"].back()["name"] = "Another mode";
    apply(snapshot, false);
    Require(board->GetActiveMode() == int(off), "MODE-001 restore Off with different catalog sizes");

    snapshot["modes"][off]["flags"] = 0xffffffffu;
    board->SetActiveMode(direct);
    board->WaitForDeviceUpdate();
    apply(snapshot, false);
    Require(board->GetActiveMode() == int(direct), "MODE-001 retain current mode if capabilities differ");
    snapshot["active_mode"] = 100000;
    snapshot["modes"].erase(snapshot["modes"].size() - 1);
    apply(snapshot, false);
    Require(board->GetActiveMode() == int(direct), "MODE-001 retain current mode for invalid stored index");

    snapshot["modes"] = json::array();
    snapshot["active_mode"] = 0;
    apply(snapshot, false);
    Require(board->GetActiveMode() == int(direct), "MODE-001 retain current mode with an empty saved catalog");
}

class MetaCallCounter : public QObject
{
public:
    int count = 0;

protected:
    bool eventFilter(QObject*, QEvent* event) override
    {
        if(event->type() == QEvent::MetaCall)
        {
            ++count;
            return(true);
        }
        return(false);
    }
};

static void TestLogSubscriptionLifetime()
{
    auto emit_dialog = []()
    {
        std::thread producer([]() { LOG_DIALOG("[THREAD-003] simulated dialog notification"); });
        producer.join();
    };

    for(int cycle = 0; cycle < 3; cycle++)
    {
        MetaCallCounter counter;
        auto window = std::make_unique<OpenRGBDialog>();
        QCoreApplication::sendPostedEvents(window.get(), QEvent::MetaCall);
        window->installEventFilter(&counter);
        emit_dialog();
        QCoreApplication::sendPostedEvents(window.get(), QEvent::MetaCall);
        Require(counter.count == 1, "THREAD-003 log posts once to the live window");
        emit_dialog();
        window.reset();
        emit_dialog();
        FlushEvents();
    }
}

static void TestLogSubscriptionInFlight()
{
    struct LogBarrier
    {
        std::promise<void> entered;
        std::shared_future<void> release;
    };
    std::promise<void> release;
    LogBarrier barrier{std::promise<void>(), release.get_future().share()};
    auto callback = +[](void* data, unsigned int, PLogMessage message)
    {
        if(message->level == LL_DIALOG)
        {
            auto* state = static_cast<LogBarrier*>(data);
            state->entered.set_value();
            state->release.wait();
        }
    };
    LogManager::get()->RegisterLogManagerCallback(callback, &barrier);
    auto entered = barrier.entered.get_future();
    std::thread producer([]() { LOG_DIALOG("[THREAD-003] in-flight simulated notification"); });
    entered.wait();

    std::promise<void> removing;
    auto started = removing.get_future();
    auto removal = std::async(std::launch::async, [&]()
    {
        removing.set_value();
        LogManager::get()->UnregisterLogManagerCallback(callback, &barrier);
    });
    started.wait();
    const auto status = removal.wait_for(std::chrono::milliseconds(30));
    release.set_value();
    producer.join();
    removal.get();
    Require(status == std::future_status::timeout, "THREAD-003 withdrawal waits for active log callback");
}

static void TestServerSubscriptionLifetime()
{
    ResourceManager* manager = ResourceManager::get();
    if(!manager->GetServer())
    {
        manager->InitializeServer();
    }
    NetworkServer* server = manager->GetServer();

    for(int cycle = 0; cycle < 3; cycle++)
    {
        server->SetHost("127.0.0.1");
        server->SetPort(AvailableLoopbackPort());
        MetaCallCounter counter;
        auto page = std::make_unique<OpenRGBServerInfoPage>();
        page->installEventFilter(&counter);
        server->StartServer();
        for(int attempt = 0; attempt < 400 && counter.count == 0; attempt++)
        {
            QCoreApplication::sendPostedEvents(page.get(), QEvent::MetaCall);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        Require(server->GetListening() && counter.count == 1, "THREAD-003 listening notification goes to the live page once");
        struct ListeningStop
        {
            NetworkServer* server;
            std::promise<void> stopped;
        } listener{server, std::promise<void>()};
        auto stopped = listener.stopped.get_future();
        server->RegisterServerListeningChangeCallback(+[](void* data)
        {
            auto* state = static_cast<ListeningStop*>(data);
            if(!state->server->GetListening())
            {
                state->stopped.set_value();
            }
        }, &listener);

        page.reset();
        std::thread producer([server]() { server->StopServer(); });
        producer.join();
        const auto status = stopped.wait_for(std::chrono::seconds(3));
        server->UnregisterInfoChangeCallbacks(&listener);
        Require(status == std::future_status::ready, "THREAD-003 loopback listener stopped");
        MetaCallCounter after_stop;
        OpenRGBServerInfoPage recreated;
        recreated.installEventFilter(&after_stop);
        std::thread offline_producer([server]() { server->StopServer(); });
        offline_producer.join();
        QCoreApplication::sendPostedEvents(&recreated, QEvent::MetaCall);
        Require(after_stop.count == 1, "THREAD-003 client-info notification goes to the recreated page once");
        FlushEvents();
    }
}

int main(int argc, char** argv)
{
    QTemporaryDir directory;
    if(!directory.isValid())
    {
        return(1);
    }

#ifdef _WIN32
    if(_wputenv_s(L"APPDATA", directory.path().toStdWString().c_str()) != 0)
    {
        return(1);
    }
#else
    qputenv("XDG_CONFIG_HOME", directory.path().toUtf8());
#endif
    QApplication app(argc, argv);
    int status = 0;

    try
    {
        if(argc == 2 && std::strcmp(argv[1], "UI-001") == 0)
        {
            TestSegmentRemoval();
            return(0);
        }
        if(argc == 2 && std::strcmp(argv[1], "UI-002") == 0)
        {
            TestSegmentCancellation();
            return(0);
        }
        if(argc == 2 && std::strcmp(argv[1], "PROFILE-001") == 0)
        {
            TestProfileWrites();
            return(0);
        }
        if(argc == 2 && std::strcmp(argv[1], "PROFILE-001-LOOPBACK") == 0)
        {
            TestProfileSaveAcknowledgement();
            std::puts("PASS PROFILE-001 local save acknowledgements");
            return(0);
        }
        if(argc == 2 && std::strcmp(argv[1], "PROFILE-004") == 0)
        {
            TestProfileMigration();
            return(0);
        }
        if(argc == 2 && std::strcmp(argv[1], "MODE-001") == 0)
        {
            TestProfileModes();
            return(0);
        }
        if(argc == 2 && std::strcmp(argv[1], "THREAD-003-LOG") == 0)
        {
            TestLogSubscriptionLifetime();
            return(0);
        }
        if(argc == 2 && std::strcmp(argv[1], "THREAD-003-SERVER") == 0)
        {
            TestServerSubscriptionLifetime();
            std::puts("PASS THREAD-003 server listening and client-info subscription lifetime");
            return(0);
        }
        TestHIDInitialization();
        std::puts("PASS D1/D2 Aura HID initialization and mapping");
        TestSizesAndPersistence();
        std::puts("PASS C1/C2/R1 zone sizes, persistence and Direct reports");
        TestZoneEditor();
        std::puts("PASS Q1/Q2/Q3/X1 zone editors and device changes");
        TestFrenchZoneAndSegmentTypes();
        std::puts("PASS Q2 French zone and segment types");
        TestLEDView();
        std::puts("PASS L1-L5 LED view state, drawing and lifecycle");
        TestLEDViewColorType();
        std::puts("PASS L3 color type changes on a generic controller");
        TestLEDViewMatrixSegment();
        std::puts("PASS L6 matrix segment geometry");
        TestProfileWrites();
        std::puts("PASS PROFILE-001 atomic profile writes");
        TestProfileMigration();
        std::puts("PASS PROFILE-004 repeatable legacy migration");
        TestProfileModes();
        std::puts("PASS MODE-001 compatible mode restoration");
        TestSegmentRemoval();
        TestSegmentCancellation();
        std::puts("PASS UI-001/UI-002 segment removal and cancellation");
        TestLogSubscriptionLifetime();
        TestLogSubscriptionInFlight();
        std::puts("PASS THREAD-003 queued log callback lifetime");
        Require(opened == closed, "All simulation handles have been closed");
    }
    catch(const std::exception& error)
    {
        std::fprintf(stderr, "FAIL %s\n", error.what());
        status = 1;
    }

    delete ResourceManager::get();
    return(status);
}
