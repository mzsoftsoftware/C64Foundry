#include "C64IODeviceManager.h"

#include "C64IODevice.h"


C64IODeviceManager::C64IODeviceManager()
{
}

C64IODeviceManager::~C64IODeviceManager()
{
}


C64IODeviceManager::RegistrationResult C64IODeviceManager::registerDevice(C64IODevice* ptrDevice)
{
    if (ptrDevice == nullptr)
        return RegistrationResult::NullDevice;

    if (isRegistered(ptrDevice))
        return RegistrationResult::AlreadyRegistered;

    const QList<quint16>& addresses = ptrDevice->ioAddresses();

    if (addresses.isEmpty())
        return RegistrationResult::NoAddresses;

    //
    // Validate the complete address list before changing the lookup table.
    //
    for (qsizetype index = 0; index < addresses.size(); ++index)
    {
        const quint16 address = addresses.at(index);

        if (address < FirstAddress || address > LastAddress)
            return RegistrationResult::InvalidAddress;

        for (qsizetype previousIndex = 0; previousIndex < index; ++previousIndex)
        {
            if (addresses.at(previousIndex) == address)
                return RegistrationResult::DuplicateAddress;
        }

        if (m_devices[addressIndex(address)] != nullptr)
            return RegistrationResult::AddressConflict;
    }

    //
    // All addresses are valid and available.
    // Registration can now be committed atomically.
    //
    for (qsizetype index = 0; index < addresses.size(); ++index)
    {
        const quint16 address = addresses.at(index);
        m_devices[addressIndex(address)] = ptrDevice;
    }

    m_registeredDevices.append(ptrDevice);

    return RegistrationResult::Success;
}


bool C64IODeviceManager::unregisterDevice(C64IODevice* ptrDevice)
{
    if (ptrDevice == nullptr)
        return false;

    const qsizetype deviceIndex = m_registeredDevices.indexOf(ptrDevice);

    if (deviceIndex < 0)
        return false;

    //
    // Remove every address belonging to this device.
    //
    for (quint16 index = 0; index < AddressCount; ++index)
    {
        if (m_devices[index] == ptrDevice)
            m_devices[index] = nullptr;
    }

    ptrDevice->takeActivityFlags();

    m_registeredDevices.removeAt(deviceIndex);

    return true;
}

bool C64IODeviceManager::isRegistered(C64IODevice* ptrDevice) const
{
    if (ptrDevice == nullptr)
        return false;

    return m_registeredDevices.contains(ptrDevice);
}


bool C64IODeviceManager::hasDevice(const quint16 address) const
{
    if (address < FirstAddress || address > LastAddress)
        return false;

    return m_devices[addressIndex(address)] != nullptr;
}

quint8 C64IODeviceManager::read(const quint16 address)
{
    if (address < FirstAddress || address > LastAddress)
        return 0xFF;

    C64IODevice* ptrDevice = m_devices[addressIndex(address)];

    if (ptrDevice == nullptr)
        return 0xFF;

    const quint8 value = ptrDevice->read(address);

    ptrDevice->recordActivity(C64IODevice::Activity::Read);

    return value;
}

void C64IODeviceManager::write(const quint16 address, const quint8 value)
{
    if (address < FirstAddress || address > LastAddress)
        return;

    C64IODevice* ptrDevice = m_devices[addressIndex(address)];

    if (ptrDevice == nullptr)
        return;

    ptrDevice->write(address, value);

    ptrDevice->recordActivity(C64IODevice::Activity::Write);
}

void C64IODeviceManager::initialize()
{
    for (C64IODevice* ptrDevice : m_registeredDevices)
    {
        if (ptrDevice != nullptr)
            ptrDevice->initialize();
    }
}


void C64IODeviceManager::reset()
{
    for (C64IODevice* ptrDevice : m_registeredDevices)
    {
        if (ptrDevice != nullptr)
            ptrDevice->reset();
    }
}

QList<C64IODeviceActivityEvent> C64IODeviceManager::takeActivityEvents()
{
    QList<C64IODeviceActivityEvent> events;

    for (C64IODevice* ptrDevice : m_registeredDevices)
    {
        if (ptrDevice == nullptr)
            continue;

        const quint8 activityFlags = ptrDevice->takeActivityFlags();

        if (activityFlags == 0)
            continue;

        C64IODeviceActivityEvent event;
        event.ptrDevice = ptrDevice;
        event.activityFlags = activityFlags;

        events.append(event);
    }

    return events;
}
