#pragma once

#include "C64IODeviceConfiguration.h"


class GeoRAMConfiguration : public C64IODeviceConfiguration
{
public:
    static constexpr quint32 Size512KB = 512;
    static constexpr quint32 Size1MB = 1024;
    static constexpr quint32 Size2MB = 2048;
    static constexpr quint32 Size4MB = 4096;

    GeoRAMConfiguration();

    quint32 sizeKB() const;
    void setSizeKB(quint32 sizeKB);

    static bool isValidSize(quint32 sizeKB);

    C64IODeviceConfiguration* clone() const override;

protected:
    bool equals(const C64IODeviceConfiguration& other) const override;

private:
    quint32 m_sizeKB = Size512KB;
};
