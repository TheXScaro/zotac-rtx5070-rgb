/*---------------------------------------------------------*\
| ZotacRTX5070Device.cpp                                    |
|                                                           |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include "ZotacRTX5070Device.h"

#include <cstring>
#include <windows.h>

/*---------------------------------------------------------*\
| NvAPI definitions (subset). Function IDs are the public   |
| nvapi_QueryInterface IDs also used by OpenRGB.            |
\*---------------------------------------------------------*/
namespace
{
    typedef void* (__cdecl *QueryInterface_t)(uint32_t id);
    typedef int   (__cdecl *Initialize_t)();
    typedef int   (__cdecl *EnumPhysicalGPUs_t)(void** handles, int32_t* count);
    typedef int   (__cdecl *GetPCIIdentifiers_t)(void* handle, uint32_t* device_id, uint32_t* subsystem_id, uint32_t* revision_id, uint32_t* ext_device_id);

    struct NV_I2C_INFO_V3
    {
        uint32_t version;
        uint32_t display_mask;
        uint8_t  is_ddc_port;
        uint8_t  i2c_dev_address;
        uint8_t* i2c_reg_address;
        uint32_t reg_addr_size;
        uint8_t* data;
        uint32_t size;
        uint32_t i2c_speed;
        uint32_t i2c_speed_khz;
        uint8_t  port_id;
        uint32_t is_port_id_set;
    };

    typedef int (__cdecl *I2CWrite_t)(void* handle, NV_I2C_INFO_V3* info);

    constexpr uint32_t ID_INITIALIZE          = 0x0150E828;
    constexpr uint32_t ID_ENUM_PHYSICAL_GPUS  = 0xE5AC921F;
    constexpr uint32_t ID_GET_PCI_IDENTIFIERS = 0x2DDFB66E;
    constexpr uint32_t ID_I2C_WRITE           = 0xE812EB07;   /* NvAPI_I2CWrite (non-Ex) */

    constexpr uint32_t NVAPI_I2C_SPEED_10KHZ  = 2;
}

ZotacRTX5070Device::ZotacRTX5070Device()
    : nvapi_module(nullptr), gpu_handle(nullptr), fn_i2c_write(nullptr), have_last_packet(false)
{
    memset(last_packet, 0, sizeof(last_packet));
}

ZotacRTX5070Device::~ZotacRTX5070Device()
{
    if(nvapi_module)
    {
        FreeLibrary((HMODULE)nvapi_module);
    }
}

bool ZotacRTX5070Device::Open()
{
    HMODULE module = LoadLibraryW(L"nvapi64.dll");
    if(!module)
    {
        last_error = "nvapi64.dll not found (no NVIDIA driver?)";
        return false;
    }
    nvapi_module = module;

    QueryInterface_t query = (QueryInterface_t)GetProcAddress(module, "nvapi_QueryInterface");
    if(!query)
    {
        last_error = "nvapi_QueryInterface not found";
        return false;
    }

    Initialize_t        nv_init  = (Initialize_t)query(ID_INITIALIZE);
    EnumPhysicalGPUs_t  nv_enum  = (EnumPhysicalGPUs_t)query(ID_ENUM_PHYSICAL_GPUS);
    GetPCIIdentifiers_t nv_pci   = (GetPCIIdentifiers_t)query(ID_GET_PCI_IDENTIFIERS);
    fn_i2c_write                 = query(ID_I2C_WRITE);

    if(!nv_init || !nv_enum || !nv_pci || !fn_i2c_write)
    {
        last_error = "required NvAPI functions not available";
        return false;
    }

    if(nv_init() != 0)
    {
        last_error = "NvAPI_Initialize failed";
        return false;
    }

    void*   handles[64] = { nullptr };
    int32_t count       = 0;
    nv_enum(handles, &count);

    for(int32_t i = 0; i < count && i < 64; i++)
    {
        uint32_t device_id = 0, subsystem_id = 0, revision_id = 0, ext_device_id = 0;
        if(nv_pci(handles[i], &device_id, &subsystem_id, &revision_id, &ext_device_id) == 0
        && device_id == PCI_DEVICE_ID && subsystem_id == PCI_SUBSYSTEM_ID)
        {
            gpu_handle = handles[i];
            return true;
        }
    }

    last_error = "ZOTAC RTX 5070 SOLID OC (19DA:1764) not found";
    return false;
}

int ZotacRTX5070Device::SetStaticColor(uint8_t r, uint8_t g, uint8_t b)
{
    uint8_t packet[PACKET_SIZE] = { 0 };
    packet[0] = 0x00;       /* zone / fixed                     */
    packet[1] = 0x01;       /* lighting on                      */
    packet[2] = 0x00;       /* mode: static                     */
    packet[3] = r;
    packet[4] = g;
    packet[5] = b;
    packet[6] = 0x2D;       /* value sent by FireStorm (unknown) */
    packet[7] = 0x0A;       /* value sent by FireStorm (unknown) */
    packet[8] = 0x01;       /* value sent by FireStorm (unknown) */
    return Send(packet);
}

int ZotacRTX5070Device::SetOff()
{
    /* Identical to the packet FireStorm sends for "Off" */
    uint8_t packet[PACKET_SIZE] = { 0 };
    packet[1] = 0x00;       /* lighting off                     */
    packet[4] = 0xFF;
    packet[5] = 0xFF;
    packet[6] = 0x2D;
    packet[7] = 0x0A;
    packet[8] = 0x01;
    return Send(packet);
}

int ZotacRTX5070Device::Send(const uint8_t* packet)
{
    std::lock_guard<std::mutex> lock(io_mutex);

    if(!gpu_handle || !fn_i2c_write)
    {
        return -1;
    }

    /* Skip identical consecutive writes (OpenRGB may refresh often) */
    if(have_last_packet && memcmp(packet, last_packet, PACKET_SIZE) == 0)
    {
        return 0;
    }

    uint8_t reg = I2C_REGISTER;
    uint8_t data[PACKET_SIZE];
    memcpy(data, packet, PACKET_SIZE);

    NV_I2C_INFO_V3 info;
    memset(&info, 0, sizeof(info));
    info.version         = (3u << 16) | (uint32_t)sizeof(NV_I2C_INFO_V3);
    info.display_mask    = 1;
    info.is_ddc_port     = 1;
    info.i2c_dev_address = (uint8_t)(I2C_ADDRESS_7BIT << 1);
    info.i2c_reg_address = &reg;
    info.reg_addr_size   = 1;
    info.data            = data;
    info.size            = PACKET_SIZE;
    info.i2c_speed       = 0xFFFF;
    info.i2c_speed_khz   = NVAPI_I2C_SPEED_10KHZ;
    info.port_id         = 1;
    info.is_port_id_set  = 1;

    int status = ((I2CWrite_t)fn_i2c_write)(gpu_handle, &info);

    if(status == 0)
    {
        memcpy(last_packet, packet, PACKET_SIZE);
        have_last_packet = true;
    }
    return status;
}
