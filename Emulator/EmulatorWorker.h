#pragma once

#include <QObject>
#include <QMutex>
#include <QWaitCondition>
#include <QElapsedTimer>
#include <QQueue>
#include <QSharedPointer>
#include <QList>

#include "EmulatorTypes.h"
#include "EmulatorRequest.h"
#include "EmulatorResponse.h"
#include "EmulatorIODeviceEvent.h"
#include "C64/IO/C64IODeviceRequest.h"
#include "C64/IO/C64IODeviceResponse.h"
#include "C64/IEC/IECResponse.h"
#include "C64/VideoFrameSource.h"

class C64Machine;
class IECSystem;
class IECDeviceFactory;
class EmulationScheduler;
class FoundryControl;
class GeoRAM;

class C64IODeviceSystem;
class IECRequest;
class IECSystemEvent;
class IECDeviceEvent;


class EmulatorWorker : public QObject
{
    Q_OBJECT

public:
    explicit EmulatorWorker(QObject* parent = nullptr);
    virtual ~EmulatorWorker();

    // Operations
    void run();
    void request(EmulatorRequest* ptrRequest);
    void request(C64IODeviceRequest* ptrRequest);
    void request(IECRequest* ptrRequest);

signals:
    // Request responses
    void requestDone(QSharedPointer<EmulatorResponse> response);
    void iecRequestDone(QSharedPointer<IECResponse> response);

    // Emulator state
    void stateChanged(Emulator::State state);
    void speedChanged(quint8 speed);
    void statisticsChanged(quint64 cycles, quint64 currentCyclesPerSecond, quint64 averageCyclesPerSecond);
    void videoFrameSourceReady(VideoFrameSource* ptrSource);

    // IO events
    void ioDeviceEventsChanged(EmulatorIODeviceEventList events);
    void ioDeviceRequestDone(QSharedPointer<C64IODeviceResponse> response);
    void ioDeviceConfigurationsChanged();
    void foundryControlStatusChanged(quint8 status);

    // IEC events
    void iecSystemEventsChanged(QList<QSharedPointer<IECSystemEvent>> events);
    void iecDeviceEventsChanged(QList<QSharedPointer<IECDeviceEvent>> events);

private:
    struct PendingRequest
    {
        enum class Type
        {
            Emulator,
            IEC,
            IODevice
        };

        Type type = Type::Emulator;

        EmulatorRequest* ptrEmulatorRequest = nullptr;
        IECRequest* ptrIECRequest = nullptr;
        C64IODeviceRequest* ptrIODeviceRequest = nullptr;
    };

    void waitForRequests();
    void processNextRequest(bool& bRestartTiming);

    EmulatorResponse::Result processRequest(const EmulatorRequest* ptrRequest, bool& bRestartTiming);
    C64IODeviceResponse::Result processIODeviceRequest(const C64IODeviceRequest* ptrRequest, C64IODeviceResponse& response);    
    IECResponse::Result processIECRequest(const IECRequest* ptrRequest, IECResponse& response);

    quint64 targetCyclesPerSecond() const;
    void synchronizeSpeed();

    void forwardFoundryControlStatusChanges();

    void forwardIODeviceEvents();
    void forwardIECEvents();

private:
    // Runtime components
    C64Machine* m_ptrMachine = nullptr;

    C64IODeviceSystem* m_ptrIODeviceSystem = nullptr;
    FoundryControl* m_ptrFoundryControl = nullptr;
    GeoRAM* m_ptrGeoRAM = nullptr;

    IECDeviceFactory* m_ptrIECDeviceFactory = nullptr;
    IECSystem* m_ptrIECSystem = nullptr;
    EmulationScheduler* m_ptrScheduler = nullptr;

    // Request queue
    QMutex m_mutex;
    QWaitCondition m_waitCondition;
    QQueue<PendingRequest> m_requests;
    bool m_bAcceptRequests = true;
    bool m_bShutdown = false;

    // Current state
    Emulator::State m_state = Emulator::State::PoweredOff;
    quint8 m_speed = 0x02;

    QElapsedTimer m_speedTimer;
    quint64 m_speedStartCycles = 0;

    // Statistics
    quint64 m_totalCycles = 0;
    quint64 m_measuredCycles = 0;
};
