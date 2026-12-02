/*---------------------------------------------------------*\
| ZotacRTX5070Plugin.cpp                                    |
|                                                           |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include "ZotacRTX5070Plugin.h"

#include <QLabel>
#include <QVBoxLayout>

#ifndef PLUGIN_VERSION
#define PLUGIN_VERSION "dev"
#endif
#ifndef PLUGIN_COMMIT
#define PLUGIN_COMMIT ""
#endif

#define LOG_LEVEL_ERROR   1     /* LL_ERROR in OpenRGB LogManager.h */
#define LOG_LEVEL_INFO    3     /* LL_INFO                          */

enum
{
    MODE_VALUE_STATIC = 0,
    MODE_VALUE_OFF    = 1,
};

/*---------------------------------------------------------*\
| Virtual controller callbacks                              |
\*---------------------------------------------------------*/
static void CB_UpdateLEDs(void* obj)          { static_cast<ZotacRTX5070Plugin*>(obj)->Apply(); }
static void CB_UpdateZoneLEDs(void* obj, int) { static_cast<ZotacRTX5070Plugin*>(obj)->Apply(); }
static void CB_UpdateSingleLED(void* obj, int){ static_cast<ZotacRTX5070Plugin*>(obj)->Apply(); }
static void CB_UpdateMode(void* obj)          { static_cast<ZotacRTX5070Plugin*>(obj)->Apply(); }
static void CB_UpdateZoneMode(void* obj, int) { static_cast<ZotacRTX5070Plugin*>(obj)->Apply(); }
static void CB_SaveMode(void* obj)            { static_cast<ZotacRTX5070Plugin*>(obj)->Apply(); }

ZotacRTX5070Plugin::ZotacRTX5070Plugin() : api(nullptr), controller(nullptr)
{
}

ZotacRTX5070Plugin::~ZotacRTX5070Plugin()
{
}

OpenRGBPluginInfo ZotacRTX5070Plugin::GetPluginInfo()
{
    OpenRGBPluginInfo info;
    info.Name            = "ZOTAC RTX 5070 SOLID OC";
    info.Description     = "Adds the SPECTRA lighting of the ZOTAC GAMING GeForce RTX 5070 SOLID OC (19DA:1764) as an OpenRGB device";
    info.Version         = PLUGIN_VERSION;
    info.Commit          = PLUGIN_COMMIT;
    info.URL             = "https://github.com/TheXScaro/zotac-rtx5070-rgb";
    info.Location        = OPENRGB_PLUGIN_LOCATION_INFORMATION;
    info.Label           = "ZOTAC RTX 5070";
    info.ProtocolVersion = 0;
    return info;
}

unsigned int ZotacRTX5070Plugin::GetPluginAPIVersion()
{
    return OPENRGB_PLUGIN_API_VERSION;
}

void ZotacRTX5070Plugin::Load(OpenRGBPluginAPIInterface* plugin_api_ptr)
{
    api = plugin_api_ptr;

    if(!device.Open())
    {
        status_text = "Not active: " + device.GetLastError();
        api->LogEntry(__FILE__, __LINE__, LOG_LEVEL_INFO, "[ZOTAC RTX 5070] %s", status_text.c_str());
        return;
    }

    RGBController_Setup setup;
    setup.description   = "ZOTAC SPECTRA lighting (NvAPI I2C 0x4A, register 0x5A)";
    setup.location      = "NvAPI I2C, port 1, address 0x4A";
    setup.name          = "ZOTAC GAMING GeForce RTX 5070 SOLID OC";
    setup.serial        = "";
    setup.vendor        = "ZOTAC";
    setup.version       = PLUGIN_VERSION;
    setup.configuration = "";
    setup.active_mode   = 0;
    setup.flags         = CONTROLLER_FLAG_VIRTUAL;
    setup.type          = DEVICE_TYPE_GPU;

    mode Static;
    Static.name         = "Static";
    Static.value        = MODE_VALUE_STATIC;
    Static.flags        = MODE_FLAG_HAS_PER_LED_COLOR | MODE_FLAG_AUTOMATIC_SAVE;
    Static.color_mode   = MODE_COLORS_PER_LED;
    setup.modes.push_back(Static);

    mode Off;
    Off.name            = "Off";
    Off.value           = MODE_VALUE_OFF;
    Off.flags           = MODE_FLAG_AUTOMATIC_SAVE;
    Off.color_mode      = MODE_COLORS_NONE;
    setup.modes.push_back(Off);

    zone gpu_zone;
    gpu_zone.name       = "GPU";
    gpu_zone.type       = ZONE_TYPE_SINGLE;
    gpu_zone.leds_count = 1;
    gpu_zone.leds_min   = 1;
    gpu_zone.leds_max   = 1;
    setup.zones.push_back(gpu_zone);

    led gpu_led;
    gpu_led.name        = "GPU";
    gpu_led.value       = 0;
    setup.leds.push_back(gpu_led);

    setup.object_ptr                                   = this;
    setup.DeviceConfigureZone                          = nullptr;
    setup.DeviceUpdateLEDs                             = CB_UpdateLEDs;
    setup.DeviceUpdateZoneLEDs                         = CB_UpdateZoneLEDs;
    setup.DeviceUpdateSingleLED                        = CB_UpdateSingleLED;
    setup.DeviceUpdateMode                             = CB_UpdateMode;
    setup.DeviceSaveMode                               = CB_SaveMode;
    setup.DeviceUpdateZoneMode                         = CB_UpdateZoneMode;
    setup.DeviceUpdateDeviceSpecificConfiguration      = nullptr;
    setup.DeviceUpdateDeviceSpecificZoneConfiguration  = nullptr;

    controller = api->CreateVirtualRGBController(&setup);
    api->RegisterVirtualRGBControllerInThread(controller);

    status_text = "Active: ZOTAC GAMING GeForce RTX 5070 SOLID OC detected";
    api->LogEntry(__FILE__, __LINE__, LOG_LEVEL_INFO, "[ZOTAC RTX 5070] %s", status_text.c_str());
}

void ZotacRTX5070Plugin::Apply()
{
    if(!controller)
    {
        return;
    }

    int active = controller->GetActiveMode();
    int status;

    if(active >= 0 && (unsigned int)active < controller->GetModeCount()
    && controller->GetModeName(active) == "Off")
    {
        status = device.SetOff();
    }
    else
    {
        RGBColor color = controller->GetColor(0);
        status = device.SetStaticColor((uint8_t)RGBGetRValue(color), (uint8_t)RGBGetGValue(color), (uint8_t)RGBGetBValue(color));
    }

    if(status != 0 && api)
    {
        api->LogEntry(__FILE__, __LINE__, LOG_LEVEL_ERROR, "[ZOTAC RTX 5070] NvAPI_I2CWrite failed with status %d", status);
    }
}

QWidget* ZotacRTX5070Plugin::GetWidget()
{
    QWidget*     widget = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(widget);
    QLabel*      label  = new QLabel(QString::fromStdString(
        "ZOTAC GAMING GeForce RTX 5070 SOLID OC\n\n" + status_text +
        "\n\nControl it from the Devices tab (modes: Static, Off)."));
    label->setWordWrap(true);
    layout->addWidget(label);
    layout->addStretch();
    return widget;
}

QMenu* ZotacRTX5070Plugin::GetTrayMenu()
{
    return nullptr;
}

void ZotacRTX5070Plugin::Unload()
{
    if(api && controller)
    {
        api->UnregisterVirtualRGBController(controller);
        api->DeleteVirtualRGBController(controller);
        controller = nullptr;
    }
}

void ZotacRTX5070Plugin::OnProfileAboutToLoad() {}
void ZotacRTX5070Plugin::OnProfileLoad(nlohmann::json) {}
nlohmann::json ZotacRTX5070Plugin::OnProfileSave() { return nlohmann::json(); }
unsigned char* ZotacRTX5070Plugin::OnSDKCommand(unsigned int, unsigned char*, unsigned int*) { return nullptr; }
void ZotacRTX5070Plugin::ProfileManagerUpdated(unsigned int) {}
void ZotacRTX5070Plugin::ResourceManagerUpdated(unsigned int) {}
void ZotacRTX5070Plugin::SettingsManagerUpdated(unsigned int) {}
