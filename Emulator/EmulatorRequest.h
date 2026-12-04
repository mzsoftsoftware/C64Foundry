
#pragma once

#include <QByteArray>
#include <QtGlobal>

#include "EmulatorTypes.h"
#include "Input/InputEvent.h"
#include "C64/C64ROMSet.h"


class EmulatorController;


class EmulatorRequest
{
public:
    using RequestId = quint64;

    enum class Type
    {
        RegisterIODevice,
        UnregisterIODevice,
        LoadROMSet,
        LoadProgram,
        Input,
        PowerOn,
        PowerOff,
        Pause,
        SoftReset,
        HardReset,
        SetSpeed,
        Shutdown
    };

    explicit EmulatorRequest(Type type)
        : m_type(type)
    {
    }

    virtual ~EmulatorRequest() = default;

    EmulatorRequest(const EmulatorRequest&) = delete;
    EmulatorRequest& operator=(const EmulatorRequest&) = delete;

    Type type() const { return m_type; }
    RequestId id() const { return m_id; }

private:
    friend class EmulatorController;

    void setId(RequestId id) { m_id = id; }

    Type m_type;
    RequestId m_id = 0;
};

class C64IODevice;


class EmulatorRequestRegisterIODevice : public EmulatorRequest
{
public:
    explicit EmulatorRequestRegisterIODevice(C64IODevice* ptrDevice)
        : EmulatorRequest(Type::RegisterIODevice)
        , m_ptrDevice(ptrDevice)
    {
    }

    C64IODevice* device() const { return m_ptrDevice; }

private:
    C64IODevice* m_ptrDevice = nullptr;
};


class EmulatorRequestUnregisterIODevice : public EmulatorRequest
{
public:
    explicit EmulatorRequestUnregisterIODevice(C64IODevice* ptrDevice)
        : EmulatorRequest(Type::UnregisterIODevice)
        , m_ptrDevice(ptrDevice)
    {
    }

    C64IODevice* device() const { return m_ptrDevice; }

private:
    C64IODevice* m_ptrDevice = nullptr;
};

class EmulatorRequestLoadROMSet : public EmulatorRequest
{
public:
    explicit EmulatorRequestLoadROMSet(const C64ROMSet& romSet)
        : EmulatorRequest(Type::LoadROMSet)
        , m_romSet(romSet)
    {
    }

    const C64ROMSet& romSet() const { return m_romSet; }

private:
    C64ROMSet m_romSet;
};


class EmulatorRequestLoadProgram : public EmulatorRequest
{
public:
    EmulatorRequestLoadProgram(quint16 address, const QByteArray& data)
        : EmulatorRequest(Type::LoadProgram)
        , m_address(address)
        , m_data(data)
    {
    }

    quint16 address() const { return m_address; }
    const QByteArray& data() const { return m_data; }

private:
    quint16 m_address;
    QByteArray m_data;
};


class EmulatorRequestInput : public EmulatorRequest
{
public:
    explicit EmulatorRequestInput(const InputEvent& event)
        : EmulatorRequest(Type::Input)
        , m_event(event)
    {
    }

    const InputEvent& event() const { return m_event; }

private:
    InputEvent m_event;
};


class EmulatorRequestPowerOn : public EmulatorRequest
{
public:
    explicit EmulatorRequestPowerOn()
        : EmulatorRequest(Type::PowerOn)
    {
    }
};


class EmulatorRequestPowerOff : public EmulatorRequest
{
public:
    explicit EmulatorRequestPowerOff()
        : EmulatorRequest(Type::PowerOff)
    {
    }
};


class EmulatorRequestPause : public EmulatorRequest
{
public:
    explicit EmulatorRequestPause(bool paused)
        : EmulatorRequest(Type::Pause)
        , m_paused(paused)
    {
    }

    bool paused() const { return m_paused; }

private:
    bool m_paused;
};


class EmulatorRequestSoftReset : public EmulatorRequest
{
public:
    explicit EmulatorRequestSoftReset()
        : EmulatorRequest(Type::SoftReset)
    {
    }
};


class EmulatorRequestHardReset : public EmulatorRequest
{
public:
    explicit EmulatorRequestHardReset()
        : EmulatorRequest(Type::HardReset)
    {
    }
};


class EmulatorRequestSetSpeed : public EmulatorRequest
{
public:
    explicit EmulatorRequestSetSpeed(Emulator::Speed speed)
        : EmulatorRequest(Type::SetSpeed)
        , m_speed(speed)
    {
    }

    Emulator::Speed speed() const { return m_speed; }

private:
    Emulator::Speed m_speed;
};


class EmulatorRequestShutdown : public EmulatorRequest
{
public:
    explicit EmulatorRequestShutdown()
        : EmulatorRequest(Type::Shutdown)
    {
    }
};
