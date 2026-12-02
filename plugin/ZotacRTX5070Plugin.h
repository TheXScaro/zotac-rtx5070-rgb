/*---------------------------------------------------------*\
| ZotacRTX5070Plugin.h                                      |
|                                                           |
|   OpenRGB 1.1 plugin (plugin API 5) that adds the         |
|   ZOTAC GAMING GeForce RTX 5070 SOLID OC as a device.     |
|                                                           |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <QObject>
#include <QWidget>
#include "OpenRGBPluginInterface.h"
#include "ZotacRTX5070Device.h"

class ZotacRTX5070Plugin : public QObject, public OpenRGBPluginInterface
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID OpenRGBPluginInterface_IID FILE "plugin.json")
    Q_INTERFACES(OpenRGBPluginInterface)

public:
    ZotacRTX5070Plugin();
    ~ZotacRTX5070Plugin() override;

    OpenRGBPluginInfo   GetPluginInfo() override;
    unsigned int        GetPluginAPIVersion() override;

    void                Load(OpenRGBPluginAPIInterface* plugin_api_ptr) override;
    QWidget*            GetWidget() override;
    QMenu*              GetTrayMenu() override;
    void                Unload() override;
    void                OnProfileAboutToLoad() override;
    void                OnProfileLoad(nlohmann::json profile_data) override;
    nlohmann::json      OnProfileSave() override;
    unsigned char*      OnSDKCommand(unsigned int pkt_id, unsigned char* pkt_data, unsigned int* pkt_size) override;

    void                ProfileManagerUpdated(unsigned int update_reason) override;
    void                ResourceManagerUpdated(unsigned int update_reason) override;
    void                SettingsManagerUpdated(unsigned int update_reason) override;

    /* Called from the virtual controller callbacks */
    void                Apply();

private:
    OpenRGBPluginAPIInterface*  api;
    RGBControllerInterface*     controller;
    ZotacRTX5070Device          device;
    std::string                 status_text;
};
