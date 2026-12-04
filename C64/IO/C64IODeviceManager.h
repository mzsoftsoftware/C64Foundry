#pragma once

#include <QList>
#include <QtGlobal>

class C64IODevice;


struct C64IODeviceActivityEvent
{
    C64IODevice* ptrDevice = nullptr;
    quint8 activityFlags = 0;
};


class C64IODeviceManager
{
public:
    enum class RegistrationResult
    {
        Success,
        NullDevice,
        AlreadyRegistered,
        NoAddresses,
        InvalidAddress,
        DuplicateAddress,
        AddressConflict
    };

    explicit C64IODeviceManager();
    ~C64IODeviceManager();

    RegistrationResult registerDevice(C64IODevice* ptrDevice);
    bool unregisterDevice(C64IODevice* ptrDevice);

    bool isRegistered(C64IODevice* ptrDevice) const;
    bool hasDevice(quint16 address) const;

    quint8 read(quint16 address);
    void write(quint16 address, quint8 value);

    QList<C64IODeviceActivityEvent> takeActivityEvents();

    void initialize();
    void reset();

private:
    static constexpr quint16 FirstAddress = 0xDE00;
    static constexpr quint16 LastAddress = 0xDFFF;
    static constexpr quint16 AddressCount = LastAddress - FirstAddress + 1;

    static constexpr quint16 addressIndex(quint16 address)
    {
        return address - FirstAddress;
    }

private:
    C64IODevice* m_devices[AddressCount] = {};
    QList<C64IODevice*> m_registeredDevices;
};
