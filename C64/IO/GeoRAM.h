#pragma once

#include <QByteArray>
#include <QList>
#include <QtGlobal>

#include "C64IODevice.h"
#include "GeoRAMConfiguration.h"


class GeoRAM : public C64IODevice
{
public:
    static constexpr quint16 MemoryWindowFirst = 0xDE00;
    static constexpr quint16 MemoryWindowLast = 0xDEFF;

    static constexpr quint16 RegisterFirst = 0xDF80;
    static constexpr quint16 RegisterLast = 0xDFFF;

    static constexpr quint16 RegisterPage = 0xDFFE;
    static constexpr quint16 RegisterBlock = 0xDFFF;

    static constexpr quint32 PageSize = 256;
    static constexpr quint32 PagesPerBlock = 64;
    static constexpr quint32 BlockSize = PageSize * PagesPerBlock;

    explicit GeoRAM();
    ~GeoRAM() override = default;

    GeoRAM(const GeoRAM&) = delete;
    GeoRAM& operator=(const GeoRAM&) = delete;

    const QList<quint16>& ioAddresses() const override;

    quint8 read(quint16 address) override;
    void write(quint16 address, quint8 value) override;

    void initialize() override;
    void reset() override;

    quint32 sizeKB() const;
    bool setSizeKB(quint32 sizeKB);

private:
    void resetRegisters();
    quint32 memoryOffset(quint16 address) const;

private:
    QList<quint16> m_ioAddresses;
    QByteArray m_memory;

    quint32 m_sizeKB = GeoRAMConfiguration::Size512KB;

    quint8 m_pageRegister = 0;
    quint8 m_blockRegister = 0;
};
