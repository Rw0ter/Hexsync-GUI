#pragma once

class CMenuDefaults
{
  public:
    static constexpr char szModelStyles[] = "Disabled|Shaded|Solid|Glow|Glow Outline|Iridescent|Water Flow|Glossy";
    static constexpr char szProfileName[] = "Rw0terX";
    static constexpr int iWatermarkDefault = 0x1f7f | (1 << 21); // Logo through Connection Status except CPU Cores, plus Username.
    static constexpr char szWatermarkOrder[] = "0123456789abcdefghijklm";
};
