#pragma once

#include <QList>
#include <QtGlobal>


class C64IODevice
{
public:
    virtual ~C64IODevice() = default;

    virtual const QList<quint16>& ioAddresses() const = 0;

    virtual quint8 read(quint16 address) = 0;
    virtual void write(quint16 address, quint8 value) = 0;

    virtual void initialize() = 0;
    virtual void reset() = 0;
};
