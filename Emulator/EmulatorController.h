#pragma once

#include <QObject>
#include <QByteArray>
#include <QSharedPointer>

#include "EmulatorTypes.h"
#include "EmulatorRequest.h"
#include "EmulatorResponse.h"
#include "EmulatorIODeviceEvent.h"

#include "C64/C64ROMSet.h"
#include "Input/InputEvent.h"
#include "C64/IO/C64IODeviceRequest.h"
#include "C64/IO/C64IODeviceResponse.h"
#include "C64/IEC/IECRequest.h"
#include "C64/IEC/IECResponse.h"
#include "C64/IEC/IECSystemEvent.h"
#include "C64/IEC/IECDeviceEvent.h"
#include "C64/VideoFrameSource.h"

class EmulatorThread;
class EmulatorWorker;
class C64IODevice;


class EmulatorController : public QObject
{
    Q_OBJECT

public:
    explicit EmulatorController(QObject* parent = nullptr);
    virtual ~EmulatorController();

    void start();

public slots:
    // Requests
    EmulatorRequest::RequestId request(EmulatorRequest* ptrRequest);
    C64IODeviceRequest::RequestId request(C64IODeviceRequest* ptrRequest);
    IECRequest::RequestId request(IECRequest* ptrRequest);

    // Emulator operations
    void loadROMSet(const C64ROMSet& romSet);
    void loadProgram(quint16 address, const QByteArray& data, bool basicProgram = false, quint16 basicEndAddress = 0);
    void input(const InputEvent& event);

    void powerOn();
    void powerOff();
    void pause(bool bPaused);
    void softReset();
    void hardReset();
    void setSpeed(quint8 speed);

signals:
    // Request responses
    void requestDone(QSharedPointer<EmulatorResponse> response);
    void ioDeviceRequestDone(QSharedPointer<C64IODeviceResponse> response);
    void iecRequestDone(QSharedPointer<IECResponse> response);

    // Emulator state
    void stateChanged(Emulator::State state);
    void speedChanged(quint8 speed);
    void statisticsChanged(quint64 cycles, quint64 currentCyclesPerSecond, quint64 averageCyclesPerSecond);
    void videoFrameSourceReady(VideoFrameSource* ptrSource);

    // IO events
    void ioDeviceEventsChanged(EmulatorIODeviceEventList events);
    void ioDeviceConfigurationsChanged();
    void foundryControlStatusChanged(quint8 status);

    // IEC events
    void iecSystemEventsChanged(IECSystemEventList events);
    void iecDeviceEventsChanged(IECDeviceEventList events);

private:
    EmulatorThread* m_ptrThread = nullptr;
    EmulatorWorker* m_ptrWorker = nullptr;

    quint64 m_nextRequestId = 1;
};
