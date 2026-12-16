#include "EmulatorWorker.h"

#include <QDebug>
#include <QMutexLocker>
#include <QThread>
#include <QMetaType>

#include "EmulationScheduler.h"

#include "C64/C64Machine.h"
#include "C64/C64Timing.h"

#include "C64/IO/C64IODevice.h"
#include "C64/IO/C64IODeviceSystem.h"
#include "C64/IO/C64IODeviceSystemRequest.h"
#include "C64/IO/FoundryControl.h"
#include "C64/IO/GeoRAM.h"

#include "C64/IEC/IECDeviceFactory.h"
#include "C64/IEC/IECSystem.h"
#include "C64/IEC/IECRequest.h"
#include "C64/IEC/IECResponse.h"
#include "C64/IEC/IECSystemEvent.h"
#include "C64/IEC/IECDeviceEvent.h"



EmulatorWorker::EmulatorWorker(QObject* parent)
    : QObject{parent}
{
    qRegisterMetaType<QSharedPointer<EmulatorResponse>>("EmulatorResponsePtr");
    qRegisterMetaType<QSharedPointer<IECResponse>>("IECResponsePtr");
    qRegisterMetaType<QSharedPointer<C64IODeviceResponse>>("C64IODeviceResponsePtr");

    qRegisterMetaType<QList<QSharedPointer<IECSystemEvent>>>("IECSystemEventList");
    qRegisterMetaType<IECDeviceEventList>("IECDeviceEventList");

    m_ptrMachine = new C64Machine();

    m_ptrFoundryControl = new FoundryControl();
    m_ptrGeoRAM = new GeoRAM();

    m_ptrIODeviceSystem = new C64IODeviceSystem(
        m_ptrMachine,
        m_ptrFoundryControl,
        m_ptrGeoRAM);

    m_ptrIECDeviceFactory = new IECDeviceFactory();
    m_ptrIECSystem = new IECSystem(m_ptrMachine, m_ptrIECDeviceFactory);
    m_ptrScheduler = new EmulationScheduler(m_ptrMachine, m_ptrIECSystem);

    qDebug() << "EmulatorWorker: created";
}

EmulatorWorker::~EmulatorWorker()
{
    // Der EmulatorThread muss vor dem Destruktor beendet worden sein.

    delete m_ptrScheduler;
    m_ptrScheduler = nullptr;

    delete m_ptrIECSystem;
    m_ptrIECSystem = nullptr;

    delete m_ptrIECDeviceFactory;
    m_ptrIECDeviceFactory = nullptr;

    delete m_ptrIODeviceSystem;
    m_ptrIODeviceSystem = nullptr;

    if (m_ptrMachine != nullptr)
    {
        if (m_ptrGeoRAM != nullptr && m_ptrMachine->isIODeviceRegistered(m_ptrGeoRAM))
            m_ptrMachine->unregisterIODevice(m_ptrGeoRAM);

        if (m_ptrFoundryControl != nullptr && m_ptrMachine->isIODeviceRegistered(m_ptrFoundryControl))
            m_ptrMachine->unregisterIODevice(m_ptrFoundryControl);
    }

    delete m_ptrMachine;
    m_ptrMachine = nullptr;

    delete m_ptrGeoRAM;
    m_ptrGeoRAM = nullptr;

    delete m_ptrFoundryControl;
    m_ptrFoundryControl = nullptr;

    qDebug() << "EmulatorWorker: destroyed";
}

void EmulatorWorker::run()
{
    qDebug() << "EmulatorWorker: run() started" << QThread::currentThreadId();

    emit videoFrameSourceReady(m_ptrMachine);
    const quint64 cyclesPerBatch = 500;
    QElapsedTimer statisticsTimer;

    while (!m_bShutdown)
    {
        if (m_state != Emulator::State::Running)
            waitForRequests();

        bool bRestartTiming = false;
        processNextRequest(bRestartTiming);

        if (m_bShutdown)
            break;

        if (bRestartTiming)
        {
            m_measuredCycles = 0;
            statisticsTimer.restart();
        }

        if (m_state != Emulator::State::Running)
            continue;

        m_ptrScheduler->runCycles(cyclesPerBatch);

        m_totalCycles += cyclesPerBatch;
        m_measuredCycles += cyclesPerBatch;

        forwardFoundryControlStatusChanges();
        forwardIODeviceEvents();
        forwardIECEvents();

        synchronizeSpeed();

        if (statisticsTimer.elapsed() >= 100)
        {
            const quint64 elapsed = static_cast<quint64>(statisticsTimer.elapsed());

            const quint64 currentCyclesPerSecond = (m_measuredCycles * 1000) / elapsed;

            const quint64 speedElapsedNanoseconds = static_cast<quint64>(m_speedTimer.nsecsElapsed());
            const quint64 speedElapsedCycles = m_totalCycles - m_speedStartCycles;

            quint64 averageCyclesPerSecond = 0;

            if (speedElapsedNanoseconds > 0)
                averageCyclesPerSecond = (speedElapsedCycles * 1000000000ULL) / speedElapsedNanoseconds;

            emit statisticsChanged(m_totalCycles, currentCyclesPerSecond, averageCyclesPerSecond);

            m_measuredCycles = 0;
            statisticsTimer.restart();
        }
    }

    m_ptrMachine->powerOff();

    if (m_state != Emulator::State::PoweredOff)
    {
        m_state = Emulator::State::PoweredOff;
        emit stateChanged(m_state);
    }

    qDebug() << "EmulatorWorker: run() finished";
}

void EmulatorWorker::request(EmulatorRequest* ptrRequest)
{
    if (ptrRequest == nullptr)
        return;

    bool bAccepted = false;

    {
        QMutexLocker locker(&m_mutex);

        if (m_bAcceptRequests)
        {
            PendingRequest request;
            request.type = PendingRequest::Type::Emulator;
            request.ptrEmulatorRequest = ptrRequest;

            m_requests.enqueue(request);
            bAccepted = true;

            // Nach Shutdown keine weiteren Requests mehr annehmen.
            // Bereits eingereihte Requests bleiben in FIFO-Reihenfolge erhalten.
            if (ptrRequest->type() == EmulatorRequest::Type::Shutdown)
                m_bAcceptRequests = false;

            m_waitCondition.wakeOne();
        }
    }

    if (!bAccepted)
    {
        const QSharedPointer<EmulatorResponse> response(
            new EmulatorResponse(ptrRequest->id(), ptrRequest->type(), EmulatorResponse::Result::Cancelled));

        delete ptrRequest;
        emit requestDone(response);
    }
}


void EmulatorWorker::request(IECRequest* ptrRequest)
{
    if (ptrRequest == nullptr)
        return;

    bool bAccepted = false;

    {
        QMutexLocker locker(&m_mutex);

        if (m_bAcceptRequests)
        {
            PendingRequest request;
            request.type = PendingRequest::Type::IEC;
            request.ptrIECRequest = ptrRequest;

            m_requests.enqueue(request);
            bAccepted = true;

            m_waitCondition.wakeOne();
        }
    }

    if (!bAccepted)
    {
        QSharedPointer<IECResponse> response(ptrRequest->createResponse());

        if (!response.isNull())
        {
            response->setResult(IECResponse::Result::Cancelled);
            emit iecRequestDone(response);
        }

        delete ptrRequest;
    }
}


void EmulatorWorker::waitForRequests()
{
    QMutexLocker locker(&m_mutex);

    while (m_requests.isEmpty())
        m_waitCondition.wait(&m_mutex);
}



void EmulatorWorker::processNextRequest(bool& bRestartTiming)
{
    PendingRequest request;

    {
        QMutexLocker locker(&m_mutex);

        if (m_requests.isEmpty())
            return;

        request = m_requests.dequeue();
    }

    if (request.type == PendingRequest::Type::IEC)
    {
        IECRequest* ptrIECRequest = request.ptrIECRequest;

        if (ptrIECRequest == nullptr)
            return;

        QSharedPointer<IECResponse> response(ptrIECRequest->createResponse());

        if (response.isNull())
        {
            delete ptrIECRequest;
            return;
        }

        const IECResponse::Result result = processIECRequest(ptrIECRequest, *response);
        response->setResult(result);

        delete ptrIECRequest;

        forwardIECEvents();

        emit iecRequestDone(response);

        return;
    }

    if (request.type == PendingRequest::Type::IODevice)
    {
        C64IODeviceRequest* ptrIODeviceRequest = request.ptrIODeviceRequest;

        if (ptrIODeviceRequest == nullptr)
            return;

        QSharedPointer<C64IODeviceResponse> response(ptrIODeviceRequest->createResponse());

        if (response.isNull())
        {
            delete ptrIODeviceRequest;
            return;
        }

        const C64IODeviceResponse::Result result =
            processIODeviceRequest(ptrIODeviceRequest, *response);

        response->setResult(result);

        const bool bConfigurationChanged =
            result == C64IODeviceResponse::Result::Success &&
            (dynamic_cast<C64IODeviceSetEnabledRequest*>(ptrIODeviceRequest) != nullptr ||
             dynamic_cast<C64IODeviceRestoreConfigurationsRequest*>(ptrIODeviceRequest) != nullptr ||
             dynamic_cast<C64IODeviceSetConfigurationRequest*>(ptrIODeviceRequest) != nullptr);

        delete ptrIODeviceRequest;

        forwardIODeviceEvents();
        forwardIECEvents();

        if (bConfigurationChanged)
            emit ioDeviceConfigurationsChanged();

        emit ioDeviceRequestDone(response);

        return;
    }

    EmulatorRequest* ptrEmulatorRequest = request.ptrEmulatorRequest;

    if (ptrEmulatorRequest == nullptr)
        return;

    const EmulatorResponse::Result result = processRequest(ptrEmulatorRequest, bRestartTiming);

    const QSharedPointer<EmulatorResponse> response(
        new EmulatorResponse(ptrEmulatorRequest->id(), ptrEmulatorRequest->type(), result));

    delete ptrEmulatorRequest;

    if (bRestartTiming && !m_bShutdown)
    {
        m_speedStartCycles = m_totalCycles;
        m_speedTimer.restart();
        m_measuredCycles = 0;
    }

    forwardIECEvents();

    emit requestDone(response);
}



EmulatorResponse::Result EmulatorWorker::processRequest(const EmulatorRequest* ptrRequest, bool& bRestartTiming)
{
    switch (ptrRequest->type())
    {
    case EmulatorRequest::Type::LoadROMSet:
    {
        if (m_state != Emulator::State::PoweredOff)
            return EmulatorResponse::Result::InvalidState;

        const EmulatorRequestLoadROMSet* ptrROMRequest =
            static_cast<const EmulatorRequestLoadROMSet*>(ptrRequest);

        if (!m_ptrMachine->loadROMSet(ptrROMRequest->romSet()))
        {
            qWarning() << "EmulatorWorker: ROM set could not be loaded";
            return EmulatorResponse::Result::Failed;
        }

        qDebug() << "EmulatorWorker: ROM set loaded";

        return EmulatorResponse::Result::Success;
    }

    case EmulatorRequest::Type::LoadProgram:
    {
        if (m_state != Emulator::State::Paused)
            return EmulatorResponse::Result::InvalidState;

        const EmulatorRequestLoadProgram* ptrProgramRequest =
            static_cast<const EmulatorRequestLoadProgram*>(ptrRequest);

        if (!m_ptrMachine->loadProgram(ptrProgramRequest->address(), ptrProgramRequest->data()))
        {
            qWarning() << "EmulatorWorker: program could not be loaded";
            return EmulatorResponse::Result::Failed;
        }

        if (ptrProgramRequest->isBasicProgram())
            m_ptrMachine->setBasicProgramEnd(ptrProgramRequest->basicEndAddress());

        qDebug() << "EmulatorWorker: program loaded";

        return EmulatorResponse::Result::Success;
    }

    case EmulatorRequest::Type::Input:
    {
        if (m_state == Emulator::State::PoweredOff)
            return EmulatorResponse::Result::InvalidState;

        const EmulatorRequestInput* ptrInputRequest =
            static_cast<const EmulatorRequestInput*>(ptrRequest);

        const InputEvent& event = ptrInputRequest->event();

        switch (event.type)
        {
        case InputEventType::KeyPress:
            m_ptrMachine->keyPress(event.key);
            break;

        case InputEventType::KeyRelease:
            m_ptrMachine->keyRelease(event.key);
            break;

        default:
            return EmulatorResponse::Result::InvalidParameter;
        }

        return EmulatorResponse::Result::Success;
    }

    case EmulatorRequest::Type::PowerOn:
    {
        if (m_state != Emulator::State::PoweredOff)
            return EmulatorResponse::Result::InvalidState;

        m_ptrMachine->powerOn();
        m_ptrIECSystem->reset();

        m_totalCycles = 0;
        m_measuredCycles = 0;

        m_state = Emulator::State::Running;
        bRestartTiming = true;

        emit stateChanged(m_state);
        emit statisticsChanged(m_totalCycles, 0, 0);

        return EmulatorResponse::Result::Success;
    }

    case EmulatorRequest::Type::PowerOff:
    {
        if (m_state == Emulator::State::PoweredOff)
            return EmulatorResponse::Result::InvalidState;

        m_ptrMachine->powerOff();

        m_state = Emulator::State::PoweredOff;

        emit stateChanged(m_state);
        emit statisticsChanged(m_totalCycles, 0, 0);

        return EmulatorResponse::Result::Success;
    }

    case EmulatorRequest::Type::Pause:
    {
        const EmulatorRequestPause* ptrPauseRequest =
            static_cast<const EmulatorRequestPause*>(ptrRequest);

        if (ptrPauseRequest->paused())
        {
            if (m_state != Emulator::State::Running)
                return EmulatorResponse::Result::InvalidState;

            m_state = Emulator::State::Paused;

            emit stateChanged(m_state);
            emit statisticsChanged(m_totalCycles, 0, 0);
        }
        else
        {
            if (m_state != Emulator::State::Paused)
                return EmulatorResponse::Result::InvalidState;

            m_state = Emulator::State::Running;
            bRestartTiming = true;

            emit stateChanged(m_state);
        }

        return EmulatorResponse::Result::Success;
    }

    case EmulatorRequest::Type::SoftReset:
    {
        if (m_state == Emulator::State::PoweredOff)
            return EmulatorResponse::Result::InvalidState;

        m_ptrMachine->softReset();
        m_ptrIECSystem->reset();

        if (m_state == Emulator::State::Running)
            bRestartTiming = true;

        return EmulatorResponse::Result::Success;
    }

    case EmulatorRequest::Type::HardReset:
    {
        if (m_state == Emulator::State::PoweredOff)
            return EmulatorResponse::Result::InvalidState;

        m_ptrMachine->hardReset();
        m_ptrIECSystem->reset();

        if (m_state == Emulator::State::Running)
            bRestartTiming = true;

        return EmulatorResponse::Result::Success;
    }

    case EmulatorRequest::Type::SetSpeed:
    {
        const EmulatorRequestSetSpeed* ptrSpeedRequest =
            static_cast<const EmulatorRequestSetSpeed*>(ptrRequest);

        const quint8 speed = ptrSpeedRequest->speed();

        if (speed < 0x01 || speed > 0x0F)
            return EmulatorResponse::Result::InvalidParameter;

        if (m_speed != speed)
        {
            m_speed = speed;
            m_ptrFoundryControl->setSpeedRegister(speed);

            if (m_state == Emulator::State::Running)
                bRestartTiming = true;

            emit speedChanged(m_speed);
        }

        return EmulatorResponse::Result::Success;
    }

    case EmulatorRequest::Type::Shutdown:
    {
        m_bShutdown = true;

        return EmulatorResponse::Result::Success;
    }

    default:
        return EmulatorResponse::Result::InvalidParameter;
    }
}


IECResponse::Result EmulatorWorker::processIECRequest(const IECRequest* ptrRequest, IECResponse& response)
{
    return m_ptrIECSystem->processRequest(*ptrRequest, response);
}


quint64 EmulatorWorker::targetCyclesPerSecond() const
{
    const quint64 c64CyclesPerSecond = m_ptrMachine->timing().cyclesPerSecond;

    if (m_speed == 0x01)
        return c64CyclesPerSecond / 2;

    if (m_speed == 0x02)
        return c64CyclesPerSecond;

    if (m_speed >= 0x03 && m_speed <= 0x0E)
        return c64CyclesPerSecond * (m_speed - 1);

    if (m_speed == 0x0F)
        return 0;

    return c64CyclesPerSecond;
}

void EmulatorWorker::synchronizeSpeed()
{
    if (m_ptrMachine->isIODeviceRegistered(m_ptrFoundryControl))
    {
        const quint8 registerSpeed = m_ptrFoundryControl->speedRegister();

        if (registerSpeed != m_speed)
        {
            m_speed = registerSpeed;

            m_speedStartCycles = m_totalCycles;
            m_speedTimer.restart();

            m_measuredCycles = 0;

            emit speedChanged(m_speed);
        }
    }

    const quint64 targetCycles = targetCyclesPerSecond();

    if (targetCycles == 0)
        return;

    const quint64 elapsedNanoseconds = static_cast<quint64>(m_speedTimer.nsecsElapsed());
    const quint64 elapsedCycles = m_totalCycles - m_speedStartCycles;
    const quint64 targetNanoseconds = (elapsedCycles * 1000000000ULL) / targetCycles;

    if (targetNanoseconds <= elapsedNanoseconds)
        return;

    const quint64 waitNanoseconds = targetNanoseconds - elapsedNanoseconds;
    const quint64 waitMicroseconds = waitNanoseconds / 1000;

    if (waitMicroseconds > 0)
        QThread::usleep(static_cast<unsigned long>(waitMicroseconds));
}

void EmulatorWorker::forwardIECEvents()
{
    const QList<QSharedPointer<IECSystemEvent>> systemEvents =
        m_ptrIECSystem->takeSystemEvents();

    if (!systemEvents.isEmpty())
        emit iecSystemEventsChanged(systemEvents);

    const IECDeviceEventList deviceEvents =
        m_ptrIECSystem->takeDeviceEvents();

    if (!deviceEvents.isEmpty())
        emit iecDeviceEventsChanged(deviceEvents);
}

void EmulatorWorker::forwardIODeviceEvents()
{
    const QList<C64IODeviceActivityEvent> activityEvents =
        m_ptrMachine->takeIODeviceActivityEvents();

    if (activityEvents.isEmpty())
        return;

    EmulatorIODeviceEventList events;

    for (const C64IODeviceActivityEvent& activityEvent : activityEvents)
    {
        if (activityEvent.ptrDevice == nullptr)
            continue;

        EmulatorIODeviceEvent event;

        if (activityEvent.ptrDevice == m_ptrFoundryControl)
        {
            event.device = Emulator::IODevice::FoundryControl;
        }
        else if (activityEvent.ptrDevice == m_ptrGeoRAM)
        {
            event.device = Emulator::IODevice::GeoRAM;
        }
        else
        {
            continue;
        }

        event.readActivity =
            (activityEvent.activityFlags &
             static_cast<quint8>(C64IODevice::Activity::Read)) != 0;

        event.writeActivity =
            (activityEvent.activityFlags &
             static_cast<quint8>(C64IODevice::Activity::Write)) != 0;

        event.pageSetActivity =
            (activityEvent.activityFlags &
             static_cast<quint8>(C64IODevice::Activity::PageSet)) != 0;

        events.append(event);
    }

    if (!events.isEmpty())
        emit ioDeviceEventsChanged(events);
}

void EmulatorWorker::request(C64IODeviceRequest* ptrRequest)
{
    if (ptrRequest == nullptr)
        return;

    bool bAccepted = false;

    {
        QMutexLocker locker(&m_mutex);

        if (m_bAcceptRequests)
        {
            PendingRequest request;
            request.type = PendingRequest::Type::IODevice;
            request.ptrIODeviceRequest = ptrRequest;

            m_requests.enqueue(request);
            bAccepted = true;

            m_waitCondition.wakeOne();
        }
    }

    if (!bAccepted)
    {
        QSharedPointer<C64IODeviceResponse> response(ptrRequest->createResponse());

        if (!response.isNull())
        {
            response->setResult(C64IODeviceResponse::Result::Cancelled);
            emit ioDeviceRequestDone(response);
        }

        delete ptrRequest;
    }
}


C64IODeviceResponse::Result EmulatorWorker::processIODeviceRequest(
    const C64IODeviceRequest* ptrRequest,
    C64IODeviceResponse& response)
{
    if (ptrRequest == nullptr || m_ptrIODeviceSystem == nullptr)
        return C64IODeviceResponse::Result::InvalidParameter;

    return m_ptrIODeviceSystem->processRequest(*ptrRequest, response);
}

void EmulatorWorker::forwardFoundryControlStatusChanges()
{
    if (m_ptrIODeviceSystem == nullptr)
        return;

    const QList<quint8> statusChanges =
        m_ptrIODeviceSystem->takeFoundryControlStatusChanges();

    for (int i = 0; i < statusChanges.size(); ++i)
        emit foundryControlStatusChanged(statusChanges.at(i));
}
