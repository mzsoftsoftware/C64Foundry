#pragma once

#include <QByteArray>
#include <QQueue>
#include <QHash>
#include <QPair>
#include <QList>
#include <QString>
#include <QtGlobal>

#include "IECFoundryDiskConfiguration.h"
#include "IECDeviceEvent.h"


class IECFoundryDisk
{
public:
    using DiskId = IECFoundryDiskConfiguration::DiskId;

    enum class SectorAccessOperation : quint8
    {
        Read,
        Write
    };
    struct SectorAccessStatus
    {
        SectorAccessOperation operation = SectorAccessOperation::Read;
        quint8 track = 0;
        quint8 sector = 0;
        bool success = false;
        QString errorMessage;
    };
    struct FileOpenResult
    {
        bool empty = false;
        quint8 firstTrack = 0;
        quint8 firstSector = 0;
    };
    struct FileDataBlock
    {
        QByteArray data;
        bool isLast = false;
        quint8 nextTrack = 0;
        quint8 nextSector = 0;
    };
    struct RelativeFileInfo
    {
        quint8 recordLength = 0;
        quint8 firstSideSectorTrack = 0;
        quint8 firstSideSector = 0;
        quint8 firstDataTrack = 0;
        quint8 firstDataSector = 0;
    };

    IECFoundryDisk(const IECFoundryDiskConfiguration& configuration);
    ~IECFoundryDisk();

    IECFoundryDisk(const IECFoundryDisk&) = delete;
    IECFoundryDisk& operator=(const IECFoundryDisk&) = delete;

    DiskId diskId() const;
    int slotIndex() const;

    bool enabled() const;
    void setEnabled(bool enabled);
    bool saveCurrentDiskOnExit() const;

    bool setConfiguration(const IECFoundryDiskConfiguration& configuration);

    QString lastError() const;

    bool hasImage() const;
    bool imageValid() const;
    QString imageFileName() const;
    bool imageModified() const;

    bool insertImage(const QString& fileName);
    bool createImage(const QString& fileName, const QByteArray& diskName, const QByteArray& diskId);
    bool addHostFile(const QString& filePath, bool programFile);
    bool ejectImage();
    bool saveImage();

    bool readSector(quint8 track, quint8 sector, QByteArray& data);
    bool writeSector(quint8 track, quint8 sector, const QByteArray& data);
    bool savePrgFile(const QByteArray& fileName, const QByteArray& data);
    bool scratchFiles(const QList<QByteArray>& fileNamePatterns);
    bool renameFile(const QByteArray& newFileName, const QByteArray& oldFileName);
    bool formatDisk(const QByteArray& diskName, const QByteArray& diskId);
    bool copyFiles(const QByteArray& newFileName, const QList<QByteArray>& sourceFileNames);

    bool createDirectoryProgram(QByteArray& program);
    bool openFile(const QByteArray& fileName, FileOpenResult& result);
    bool readFileBlock(quint8 track, quint8 sector, FileDataBlock& block);
    bool readFileData(const QByteArray& fileName, quint8 expectedFileType, QByteArray& data);

    QQueue<IECDriveImageEvent> takeImageEvents();
    QQueue<SectorAccessStatus> takeSectorAccessEvents();

    void setDosStatus(quint8 code, const QByteArray& message, quint8 track = 0, quint8 sector = 0);
    QByteArray takeDosStatus();
    QByteArray dosStatusText() const;

    bool beginFileWrite(quint8 channel, const QByteArray& fileName, bool sequential, bool replaceExisting = false);
    bool appendFileWriteData(quint8 channel, const QByteArray& data);
    bool finishFileWrite(quint8 channel);
    void cancelFileWrite(quint8 channel);

    bool openRelativeFile(const QByteArray& fileName, quint8 requestedRecordLength, RelativeFileInfo& result);
    bool readRelativeRecord(const QByteArray& fileName, quint16 recordNumber, QByteArray& record);
    bool writeRelativeRecord(const QByteArray& fileName, quint16 recordNumber, const QByteArray& record);

    bool validateDisk();
    bool allocateDiskSector(quint8 track, quint8 sector);

private:
    static int sectorsOnTrack(int track);
    static int sectorOffset(int track, int sector);

    static QByteArray normalizeDiskFileName(QByteArray fileName);
    static bool matchesFileName(const QByteArray& pattern, const QByteArray& fileName);

    bool saveImageInternal();

    bool createDirectoryHeader(const QByteArray& bam, QByteArray& header);
    bool createDirectoryEntry(const QByteArray& directorySector, int entryOffset, QByteArray& entry);
    bool createDirectoryFooter(quint16 freeBlocks, QByteArray& footer);

    void recordImageEvent(IECDriveImageEvent::Type type, const QString& fileName = QString(), const QString& errorMessage = QString());
    void recordSectorAccess(SectorAccessOperation operation, quint8 track, quint8 sector, bool success, const QString& errorMessage);
    bool readSectorInternal(quint8 track, quint8 sector, QByteArray& data, bool recordAccess);

    bool findRelativeFileEntry(const QByteArray& fileName, int& directoryEntryPosition, QByteArray& directoryEntry) const;
    bool loadRelativeFileLayout(const QByteArray& directoryEntry, QList<QPair<quint8, quint8>>& sideSectors, QList<QPair<quint8, quint8>>& dataSectors) const;
    bool ensureRelativeDataSectors(int directoryEntryPosition, QByteArray& directoryEntry, quint16 requiredDataSectorCount, QList<QPair<quint8, quint8>>& sideSectors, QList<QPair<quint8, quint8>>& dataSectors);
    bool writeRelativeSideSectors(const QList<QPair<quint8, quint8>>& sideSectors, const QList<QPair<quint8, quint8>>& dataSectors, quint8 recordLength);
    bool markSectorAllocatedInBam(QByteArray& bam, quint8 track, quint8 sector) const;

    struct FileWriteState
    {
        QByteArray fileName;
        QByteArray buffer;
        QList<QPair<quint8, quint8>> sectors;
        QList<QPair<quint8, quint8>> replacedSectors;
        quint32 dataSize = 0;
        int replacedDirectoryEntryPosition = -1;
        bool sequential = false;
        bool replacingExisting = false;
    };

    bool allocateWriteSector(quint8& track, quint8& sector);
    bool writeFileWriteSector(const FileWriteState& state, quint8 nextTrack, quint8 nextSector, bool last);
    bool releaseFileWriteSectors(const FileWriteState& state);
    bool findDirectoryEntryPosition(int& entryPosition);
    bool fileNameExists(const QByteArray& fileName) const;
    bool findExistingFileEntry(const QByteArray& fileName, int& directoryEntryPosition, QList<QPair<quint8, quint8>>& sectors) const;
    bool releaseDiskSectors(const QList<QPair<quint8, quint8>>& sectors);

    bool validateDiskInternal();


private:
    DiskId m_diskId = 0;
    int m_slotIndex = 0;

    bool m_enabled = false;
    bool m_saveCurrentDiskOnExit = false;

    QString m_imageFileName;
    QByteArray m_imageData;
    bool m_imageValid = false;
    bool m_imageModified = false;

    QString m_lastError;
    QQueue<IECDriveImageEvent> m_imageEvents;
    QQueue<SectorAccessStatus> m_sectorAccessEvents;

    quint8 m_dosStatusCode = 0;
    QByteArray m_dosStatusMessage = QByteArrayLiteral("OK");
    quint8 m_dosStatusTrack = 0;
    quint8 m_dosStatusSector = 0;

    QHash<quint8, FileWriteState> m_fileWriteStates;
};
