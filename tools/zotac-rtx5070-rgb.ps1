<#
.SYNOPSIS
    Set the SPECTRA lighting of a ZOTAC GAMING GeForce RTX 5070 SOLID OC
    (PCI 10DE:2F04, subsystem 19DA:1764) without FireStorm or OpenRGB.

.DESCRIPTION
    Sends one 32-byte block to the lighting controller through NvAPI I2C
    (address 0x4A, register 0x5A), exactly like FireStorm does.
    The card stores the setting, so nothing keeps running afterwards.
    Must be run as Administrator. Close FireStorm first.

.EXAMPLE
    .\zotac-rtx5070-rgb.ps1 -Color FF1E00
.EXAMPLE
    .\zotac-rtx5070-rgb.ps1 -Off
#>
param(
    [ValidatePattern('^#?[0-9A-Fa-f]{6}$')][string]$Color,
    [switch]$Off
)

if (-not $Off -and -not $Color) { throw 'Use -Color RRGGBB or -Off' }

Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;

public static class ZotacRtx5070
{
    [StructLayout(LayoutKind.Sequential)]
    struct NV_I2C_INFO_V3
    {
        public uint version; public uint display_mask; public byte is_ddc_port; public byte i2c_dev_address;
        public IntPtr i2c_reg_address; public uint reg_addr_size; public IntPtr data; public uint size;
        public uint i2c_speed; public uint i2c_speed_khz; public byte port_id; public uint is_port_id_set;
    }
    [DllImport("nvapi64.dll", EntryPoint = "nvapi_QueryInterface", CallingConvention = CallingConvention.Cdecl)]
    static extern IntPtr QueryInterface(uint id);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate int InitFn();
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate int EnumFn([Out] IntPtr[] h, out int n);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate int PciFn(IntPtr h, out uint dev, out uint sub, out uint rev, out uint ext);
    [UnmanagedFunctionPointer(CallingConvention.Cdecl)] delegate int I2CFn(IntPtr h, ref NV_I2C_INFO_V3 info);
    static T Fn<T>(uint id) where T : class
    {
        IntPtr p = QueryInterface(id);
        if (p == IntPtr.Zero) throw new Exception("NvAPI function 0x" + id.ToString("X8") + " not available");
        return Marshal.GetDelegateForFunctionPointer(p, typeof(T)) as T;
    }

    // Returns the NvAPI status (0 = OK), -1001 if the card is not present.
    public static int Send(byte[] payload)
    {
        if (Fn<InitFn>(0x0150E828)() != 0) return -1000;                 // NvAPI_Initialize
        IntPtr[] h = new IntPtr[64]; int n;
        Fn<EnumFn>(0xE5AC921F)(h, out n);                                 // NvAPI_EnumPhysicalGPUs
        var pci = Fn<PciFn>(0x2DDFB66E);                                  // NvAPI_GPU_GetPCIIdentifiers
        IntPtr gpu = IntPtr.Zero;
        for (int i = 0; i < n; i++)
        {
            uint dev, sub, rev, ext;
            pci(h[i], out dev, out sub, out rev, out ext);
            if (dev == 0x2F0410DE && sub == 0x176419DA) gpu = h[i];
        }
        if (gpu == IntPtr.Zero) return -1001;                             // not this card: write nothing

        IntPtr reg = Marshal.AllocHGlobal(1), data = Marshal.AllocHGlobal(32);
        try
        {
            Marshal.WriteByte(reg, 0x5A);
            Marshal.Copy(payload, 0, data, 32);
            var info = new NV_I2C_INFO_V3();
            info.version = (uint)((3 << 16) | Marshal.SizeOf(typeof(NV_I2C_INFO_V3)));
            info.display_mask = 1; info.is_ddc_port = 1; info.i2c_dev_address = 0x4A << 1;
            info.i2c_reg_address = reg; info.reg_addr_size = 1; info.data = data; info.size = 32;
            info.i2c_speed = 0xFFFF; info.i2c_speed_khz = 2; info.port_id = 1; info.is_port_id_set = 1;
            return Fn<I2CFn>(0xE812EB07)(gpu, ref info);                  // NvAPI_I2CWrite
        }
        finally { Marshal.FreeHGlobal(reg); Marshal.FreeHGlobal(data); }
    }
}
'@

$p = New-Object byte[] 32
$p[6] = 0x2D; $p[7] = 0x0A; $p[8] = 0x01
if ($Off) {
    $p[4] = 0xFF; $p[5] = 0xFF                      # identical to FireStorm's "Off" packet
} else {
    $h = $Color.TrimStart('#')
    $p[1] = 0x01                                    # on
    $p[3] = [Convert]::ToByte($h.Substring(0,2),16)
    $p[4] = [Convert]::ToByte($h.Substring(2,2),16)
    $p[5] = [Convert]::ToByte($h.Substring(4,2),16)
}

$status = [ZotacRtx5070]::Send($p)
switch ($status) {
    0       { Write-Host 'OK' }
    -1001   { Write-Error 'ZOTAC RTX 5070 SOLID OC (19DA:1764) not found - nothing was written' }
    default { Write-Error "NvAPI_I2CWrite returned $status (run as Administrator, close FireStorm)" }
}
exit $status
