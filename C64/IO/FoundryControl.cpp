#include "FoundryControl.h"


FoundryControl::FoundryControl()
{
    for (quint16 address = FirstAddress; address <= LastAddress; ++address)
        m_ioAddresses.append(address);
}


const QList<quint16>& FoundryControl::ioAddresses() const
{
    return m_ioAddresses;
}


quint8 FoundryControl::read(const quint16 address)
{
    switch (address)
    {
    case RegisterSpeed:
        return m_speedRegister;

    case RegisterCommand:
        return m_commandRegister;

    case RegisterStatus:
        return m_statusRegister;

    default:
        break;
    }

    if (address >= RegisterParameter0 && address <= RegisterParameter4)
        return m_parameters[address - RegisterParameter0];

    if (address >= RegisterResult0 && address <= RegisterResult7)
        return m_results[address - RegisterResult0];

    return 0xFF;
}

void FoundryControl::write(const quint16 address, const quint8 value)
{
    switch (address)
    {
    case RegisterSpeed:
        if (value >= SpeedHalf && value <= SpeedWarp)
            m_speedRegister = value;
        return;

    case RegisterCommand:
        m_commandRegister = value;
        return;

    case RegisterStatus:
        if (m_statusRegister != value ||
            (value >= StatusUserEvent1 && value <= StatusUserEvent5))
        {
            m_statusRegister = value;
            m_statusChanges.enqueue(value);
        }
        return;

    default:
        break;
    }

    if (address >= RegisterParameter0 && address <= RegisterParameter4)
    {
        m_parameters[address - RegisterParameter0] = value;
        return;
    }

    if (address >= RegisterResult0 && address <= RegisterResult7)
        return;
}

void FoundryControl::initialize()
{
    resetCommandState();
}


void FoundryControl::reset()
{
    resetCommandState();
}


void FoundryControl::resetCommandState()
{
    m_commandRegister = 0;
    m_statusRegister = StatusReady;
    m_statusChanges.clear();

    for (quint8 index = 0; index < ParameterCount; ++index)
        m_parameters[index] = 0;

    for (quint8 index = 0; index < ResultCount; ++index)
        m_results[index] = 0;
}

quint8 FoundryControl::speedRegister() const
{
    return m_speedRegister;
}


void FoundryControl::setSpeedRegister(quint8 speed)
{
    if (speed >= SpeedHalf && speed <= SpeedWarp)
        m_speedRegister = speed;
}

QList<quint8> FoundryControl::takeStatusChanges()
{
    QList<quint8> changes;

    while (!m_statusChanges.isEmpty())
        changes.append(m_statusChanges.dequeue());

    return changes;
}
