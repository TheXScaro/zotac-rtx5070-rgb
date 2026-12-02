/*---------------------------------------------------------*\
| ZotacRTX5070Device.h                                      |
|                                                           |
|   Direct NvAPI I2C access to the SPECTRA lighting         |
|   controller of the ZOTAC GAMING GeForce RTX 5070         |
|   SOLID OC (PCI 10DE:2F04, subsystem 19DA:1764).          |
|                                                           |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <cstdint>
#include <mutex>
#include <string>

class ZotacRTX5070Device
{
public:
    static constexpr uint32_t PCI_DEVICE_ID    = 0x2F0410DE;   /* NVIDIA 10DE : RTX 5070 2F04     */
    static constexpr uint32_t PCI_SUBSYSTEM_ID = 0x176419DA;   /* ZOTAC  19DA : RTX 5070 SOLID OC  */
    static constexpr uint8_t  I2C_ADDRESS_7BIT = 0x4A;
    static constexpr uint8_t  I2C_REGISTER     = 0x5A;
    static constexpr int      PACKET_SIZE      = 32;

    ZotacRTX5070Device();
    ~ZotacRTX5070Device();

    /* Loads NvAPI and looks for the card. Returns true if found. */
    bool        Open();
    bool        IsOpen() const { return gpu_handle != nullptr; }
    std::string GetLastError() const { return last_error; }

    /* Static color (on) or lights off. Returns the NvAPI status (0 = OK). */
    int         SetStaticColor(uint8_t r, uint8_t g, uint8_t b);
    int         SetOff();

private:
    int         Send(const uint8_t* packet);

    void*       nvapi_module;
    void*       gpu_handle;
    void*       fn_i2c_write;
    std::mutex  io_mutex;
    uint8_t     last_packet[PACKET_SIZE];
    bool        have_last_packet;
    std::string last_error;
};
