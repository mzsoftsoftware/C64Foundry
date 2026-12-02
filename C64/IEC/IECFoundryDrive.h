#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QtGlobal>

#include "IECDevice.h"
#include "IECFoundryDriveConfiguration.h"


class IECFoundryDisk;


class IECFoundryDrive : public IECDevice
{
public:
    using DiskId = IECFoundryDiskConfiguration::DiskId;

    explicit IECFoundryDrive(DeviceId id);
    virtual ~IECFoundryDrive();

    IECFoundryDrive(const IECFoundryDrive&) = delete;
    IECFoundryDrive& operator=(const IECFoundryDrive&) = delete;

    bool setConfiguration(const IECFoundryDriveConfiguration& configuration);
    IECFoundryDriveConfiguration configuration() const;

    int diskCount() const;
    IECFoundryDisk* disk(int slotIndex) const;
    IECFoundryDisk* diskByDeviceNumber(quint8 deviceNumber) const;

    bool setDiskEnabled(quint8 deviceNumber, bool enabled);
    bool insertImage(quint8 deviceNumber, const QString& fileName);
    bool ejectImage(quint8 deviceNumber);
    bool saveImage(quint8 deviceNumber);

    void reset() override;
    void processEvent(const IECProtocolEvent& event, IECProtocolResponse& response) override;
    IECDeviceEventList takeEvents() override;

private:
    enum class ChannelType : quint8
    {
        None,
        File,
        DosCommand,
        BlockRead,
        BlockWrite
    };

    struct ChannelState
    {
        ChannelType type = ChannelType::None;
        bool opened = false;
        bool readingFile = false;
        bool fileReadInitialized = false;
        bool saveNameReceived = false;
        bool writingFile = false;
        bool directBuffer = false;
        bool directBufferOverflow = false;
        bool sequentialWrite = false;
        bool relativeFile = false;
        QByteArray fileName;
        QByteArray inputBuffer;
        QByteArray blockBuffer;
        QByteArray fileBuffer;
        QByteArray relativeRecordBuffer;
        int fileBufferPosition = 0;
        int relativeRecordBufferPosition = 0;
        bool fileReadLastBlock = false;
        quint8 fileNextTrack = 0;
        quint8 fileNextSector = 0;
        quint8 relativeRecordLength = 0;
        quint8 relativeBytePosition = 1;
        quint16 relativeRecordNumber = 1;
        quint8 currentTrack = 0;
        quint8 currentSector = 0;
        int bufferPosition = 0;
    };

    struct DiskChannelState
    {
        QList<ChannelState> channels;
    };

    IECFoundryDisk* findDisk(quint8 deviceNumber) const;
    ChannelState* findChannelState(quint8 deviceNumber, quint8 channel);
    void collectDiskEvents();
    bool prepareNextFileBlock(IECFoundryDisk* ptrDisk, ChannelState& channelState, IECProtocolResponse& response);
    void processDosCommand(quint8 deviceNumber, IECFoundryDisk* ptrDisk, const QByteArray& command);
    bool prepareNextBlockReadByte(ChannelState& channelState, IECProtocolResponse& response);
    bool prepareNextRelativeRecordByte(IECFoundryDisk* ptrDisk, ChannelState& channelState, IECProtocolResponse& response);
    void processDosCommandInternal(quint8 deviceNumber, IECFoundryDisk* ptrDisk, const QByteArray& command);

private:
    IECFoundryDriveConfiguration m_configuration;
    QList<IECFoundryDisk*> m_disks;
    QList<DiskChannelState> m_channelStates;
    IECDeviceEventList m_events;
    DiskId m_nextDiskId = 1;
    quint64 m_dosCommandSequence = 0;
    quint64 m_lastDosCommandSequence = 0;
};
