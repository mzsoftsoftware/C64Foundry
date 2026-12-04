#pragma once

#include <QList>
#include <QtGlobal>


class C64IODeviceManager;


class C64IODevice
{
public:
    enum class Activity : quint8
    {
        Read = 0x01,
        Write = 0x02,
        PageSet = 0x04
    };

public:
    virtual ~C64IODevice() = default;

    virtual const QList<quint16>& ioAddresses() const = 0;

    virtual quint8 read(quint16 address) = 0;
    virtual void write(quint16 address, quint8 value) = 0;

    virtual void initialize() = 0;
    virtual void reset() = 0;

    quint8 takeActivityFlags()
    {
        const quint8 flags = m_activityFlags;
        m_activityFlags = 0;
        return flags;
    }

protected:
    void recordActivity(Activity activity)
    {
        m_activityFlags |= static_cast<quint8>(activity);
    }

private:
    friend class C64IODeviceManager;

    quint8 m_activityFlags = 0;
};
