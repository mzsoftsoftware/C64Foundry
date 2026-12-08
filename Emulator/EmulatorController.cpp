#include "EmulatorController.h"

#include <QDebug>
#include <QThread>
#include <QMetaType>

#include "Emulator/EmulatorThread.h"
#include "Emulator/EmulatorWorker.h"
#include "C64/IO/C64IODevice.h"


EmulatorController::EmulatorController(QObject* parent)
    : QObject(parent)
{
    qDebug() << "EmulatorController: created" << QThread::currentThreadId();

    qRegisterMetaType<QSharedPointer<EmulatorResponse>>("EmulatorResponsePtr");
    qRegisterMetaType<QSharedPointer<C64IODeviceResponse>>("C64IODeviceResponsePtr");
    qRegisterMetaType<QSharedPointer<IECResponse>>("IECResponsePtr");

    qRegisterMetaType<EmulatorIODeviceEventList>("EmulatorIODeviceEventList");

    qRegisterMetaType<IECSystemEventList>("IECSystemEventList");
    qRegisterMetaType<IECDeviceEventList>("IECDeviceEventList");

    qRegisterMetaType<VideoFrameSource*>("VideoFrameSource*");

    m_ptrWorker = new EmulatorWorker();
    m_ptrThread = new EmulatorThread(m_ptrWorker, this);

    // Request responses
    connect(m_ptrWorker, &EmulatorWorker::requestDone,
            this, &EmulatorController::requestDone,
            Qt::QueuedConnection);

    connect(m_ptrWorker, &EmulatorWorker::iecRequestDone,
            this, &EmulatorController::iecRequestDone,
            Qt::QueuedConnection);

    // Emulator state
    connect(m_ptrWorker, &EmulatorWorker::stateChanged,
            this, &EmulatorController::stateChanged,
            Qt::QueuedConnection);

    connect(m_ptrWorker, &EmulatorWorker::speedChanged,
            this, &EmulatorController::speedChanged,
            Qt::QueuedConnection);

    connect(m_ptrWorker, &EmulatorWorker::statisticsChanged,
            this, &EmulatorController::statisticsChanged,
            Qt::QueuedConnection);

    // IO events
    connect(m_ptrWorker, &EmulatorWorker::ioDeviceEventsChanged,
            this, &EmulatorController::ioDeviceEventsChanged,
            Qt::QueuedConnection);
    connect(m_ptrWorker, &EmulatorWorker::ioDeviceRequestDone,
            this, &EmulatorController::ioDeviceRequestDone,
            Qt::QueuedConnection);
    connect(m_ptrWorker, &EmulatorWorker::ioDeviceConfigurationsChanged,
            this, &EmulatorController::ioDeviceConfigurationsChanged,
            Qt::QueuedConnection);

    // IEC events
    connect(m_ptrWorker, &EmulatorWorker::iecSystemEventsChanged,
            this, &EmulatorController::iecSystemEventsChanged,
            Qt::QueuedConnection);

    connect(m_ptrWorker, &EmulatorWorker::iecDeviceEventsChanged,
            this, &EmulatorController::iecDeviceEventsChanged,
            Qt::QueuedConnection);

    connect(m_ptrWorker, &EmulatorWorker::videoFrameSourceReady,
            this, &EmulatorController::videoFrameSourceReady,
            Qt::QueuedConnection);
}


EmulatorController::~EmulatorController()
{
    qDebug() << "EmulatorController: shutting down";

    request(new EmulatorRequestShutdown());
    m_ptrThread->wait();

    delete m_ptrWorker;
    m_ptrWorker = nullptr;

    qDebug() << "EmulatorController: destroyed";
}

void EmulatorController::start()
{
    if (!m_ptrThread->isRunning())
        m_ptrThread->start();
}

EmulatorRequest::RequestId EmulatorController::request(EmulatorRequest* ptrRequest)
{
    if (ptrRequest == nullptr)
        return 0;

    const EmulatorRequest::RequestId id = m_nextRequestId++;

    ptrRequest->setId(id);
    m_ptrWorker->request(ptrRequest);

    return id;
}


IECRequest::RequestId EmulatorController::request(IECRequest* ptrRequest)
{
    if (ptrRequest == nullptr)
        return 0;

    const IECRequest::RequestId id = m_nextRequestId++;

    ptrRequest->setId(id);
    m_ptrWorker->request(ptrRequest);

    return id;
}


void EmulatorController::loadROMSet(const C64ROMSet& romSet)
{
    request(new EmulatorRequestLoadROMSet(romSet));
}


void EmulatorController::loadProgram(quint16 address, const QByteArray& data)
{
    request(new EmulatorRequestLoadProgram(address, data));
}


void EmulatorController::input(const InputEvent& event)
{
    request(new EmulatorRequestInput(event));
}


void EmulatorController::powerOn()
{
    request(new EmulatorRequestPowerOn());
}


void EmulatorController::powerOff()
{
    request(new EmulatorRequestPowerOff());
}


void EmulatorController::pause(bool bPaused)
{
    request(new EmulatorRequestPause(bPaused));
}


void EmulatorController::softReset()
{
    request(new EmulatorRequestSoftReset());
}


void EmulatorController::hardReset()
{
    request(new EmulatorRequestHardReset());
}


void EmulatorController::setSpeed(quint8 speed)
{
    request(new EmulatorRequestSetSpeed(speed));
}

void EmulatorController::setIODeviceEnabled(Emulator::IODevice device, bool enabled)
{
    request(new EmulatorRequestSetIODeviceEnabled(device, enabled));
}


C64IODeviceRequest::RequestId EmulatorController::request(C64IODeviceRequest* ptrRequest)
{
    if (ptrRequest == nullptr)
        return 0;

    const C64IODeviceRequest::RequestId id = m_nextRequestId++;

    ptrRequest->setId(id);
    m_ptrWorker->request(ptrRequest);

    return id;
}
