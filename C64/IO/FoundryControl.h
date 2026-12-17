#pragma once

#include <QList>
#include <QQueue>
#include <QtGlobal>

#include "C64IODevice.h"


class FoundryControl : public C64IODevice
{
public:
    static constexpr quint16 FirstAddress = 0xDF10;
    static constexpr quint16 LastAddress = 0xDF1F;

    static constexpr quint16 RegisterSpeed = 0xDF10;
    static constexpr quint16 RegisterCommand = 0xDF11;
    static constexpr quint16 RegisterStatus = 0xDF12;

    static constexpr quint16 RegisterParameter0 = 0xDF13;
    static constexpr quint16 RegisterParameter4 = 0xDF17;

    static constexpr quint16 RegisterResult0 = 0xDF18;
    static constexpr quint16 RegisterResult7 = 0xDF1F;

    static constexpr quint8 SpeedHalf = 0x01;
    static constexpr quint8 SpeedNormal = 0x02;
    static constexpr quint8 SpeedWarp = 0x0F;

    static constexpr quint8 StatusReady = 0x00;
    static constexpr quint8 StatusRunning = 0x01;
    static constexpr quint8 StatusBusy = StatusRunning;
    static constexpr quint8 StatusDone = 0x02;
    static constexpr quint8 StatusError = 0x03;

    static constexpr quint8 StatusUserEvent1 = 0x04;
    static constexpr quint8 StatusUserEvent2 = 0x05;
    static constexpr quint8 StatusUserEvent3 = 0x06;
    static constexpr quint8 StatusUserEvent4 = 0x07;
    static constexpr quint8 StatusUserEvent5 = 0x08;

    static constexpr quint8 ParameterCount = 5;
    static constexpr quint8 ResultCount = 8;

    explicit FoundryControl();
    ~FoundryControl() override = default;

    FoundryControl(const FoundryControl&) = delete;
    FoundryControl& operator=(const FoundryControl&) = delete;

    const QList<quint16>& ioAddresses() const override;

    quint8 read(quint16 address) override;
    void write(quint16 address, quint8 value) override;

    void initialize() override;
    void reset() override;

    quint8 speedRegister() const;
    void setSpeedRegister(quint8 speed);

    QList<quint8> takeStatusChanges();

private:
    void resetCommandState();

private:
    QList<quint16> m_ioAddresses;
    QQueue<quint8> m_statusChanges;

    quint8 m_speedRegister = SpeedNormal;
    quint8 m_commandRegister = 0;
    quint8 m_statusRegister = StatusReady;

    quint8 m_parameters[ParameterCount] = {};
    quint8 m_results[ResultCount] = {};
};
