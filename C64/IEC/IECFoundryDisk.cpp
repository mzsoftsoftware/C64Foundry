#include "IECFoundryDisk.h"

#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSet>


IECFoundryDisk::IECFoundryDisk(const IECFoundryDiskConfiguration& configuration)
{
    setConfiguration(configuration);
}

IECFoundryDisk::~IECFoundryDisk()
{
}


IECFoundryDisk::DiskId IECFoundryDisk::diskId() const
{
    return m_diskId;
}

int IECFoundryDisk::slotIndex() const
{
    return m_slotIndex;
}

bool IECFoundryDisk::enabled() const
{
    return m_enabled;
}
void IECFoundryDisk::setEnabled(const bool enabled)
{
    m_enabled = enabled;
}

bool IECFoundryDisk::saveCurrentDiskOnExit() const
{
    return m_saveCurrentDiskOnExit;
}

bool IECFoundryDisk::setConfiguration(const IECFoundryDiskConfiguration& configuration)
{
    m_diskId = configuration.diskId();
    m_slotIndex = configuration.slotIndex();
    m_enabled = configuration.enabled();
    m_saveCurrentDiskOnExit = configuration.saveCurrentDiskOnExit();

    if (configuration.imageFileName() != m_imageFileName)
        insertImage(configuration.imageFileName());

    return true;
}

QString IECFoundryDisk::lastError() const
{
    return m_lastError;
}


bool IECFoundryDisk::hasImage() const
{
    return !m_imageFileName.isEmpty();
}
bool IECFoundryDisk::imageValid() const
{
    return m_imageValid;
}
QString IECFoundryDisk::imageFileName() const
{
    return m_imageFileName;
}
bool IECFoundryDisk::imageModified() const
{
    return m_imageModified;
}


bool IECFoundryDisk::insertImage(const QString& fileName)
{
    m_lastError.clear();

    if (fileName.isEmpty())
        return ejectImage();

    // Das bisherige Image darf das Ersetzen nicht verhindern.
    if (m_imageModified && !saveImageInternal())
    {
        recordImageEvent(IECDriveImageEvent::Type::Error,
                         m_imageFileName,
                         m_lastError);
    }

    m_imageFileName = fileName;
    m_imageData.clear();
    m_imageValid = false;
    m_imageModified = false;
    m_lastError.clear();

    QFile file(fileName);

    if (!file.open(QIODevice::ReadOnly))
    {
        m_lastError = QStringLiteral("Image konnte nicht geöffnet werden: %1\n%2")
                          .arg(fileName, file.errorString());

        recordImageEvent(IECDriveImageEvent::Type::ImageInvalid,
                         fileName,
                         m_lastError);

        recordImageEvent(IECDriveImageEvent::Type::Error,
                         fileName,
                         m_lastError);

        return false;
    }

    const QByteArray imageData = file.readAll();

    if (file.error() != QFileDevice::NoError)
    {
        m_lastError = QStringLiteral("Fehler beim Lesen des Images: %1\n%2")
        .arg(fileName, file.errorString());

        recordImageEvent(IECDriveImageEvent::Type::ImageInvalid,
                         fileName,
                         m_lastError);

        recordImageEvent(IECDriveImageEvent::Type::Error,
                         fileName,
                         m_lastError);

        return false;
    }

    m_imageData = imageData;
    m_imageValid = true;

    recordImageEvent(IECDriveImageEvent::Type::ImageInserted, fileName);

    return true;
}
bool IECFoundryDisk::ejectImage()
{
    m_lastError.clear();

    if (m_imageModified && !saveImageInternal())
    {
        recordImageEvent(
            IECDriveImageEvent::Type::Error,
            m_imageFileName,
            m_lastError);

        return false;
    }

    const QString previousFileName = m_imageFileName;

    m_imageFileName.clear();
    m_imageData.clear();
    m_imageValid = false;
    m_imageModified = false;

    recordImageEvent(
        IECDriveImageEvent::Type::ImageEjected,
        previousFileName);

    return true;
}

bool IECFoundryDisk::saveImage()
{
    m_lastError.clear();

    if (saveImageInternal())
        return true;

    recordImageEvent(IECDriveImageEvent::Type::Error,
                     m_imageFileName,
                     m_lastError);

    return false;
}

bool IECFoundryDisk::saveImageInternal()
{
    if (!imageValid())
    {
        m_lastError = QStringLiteral("Es ist kein Image zum Speichern geladen.");
        return false;
    }

    QSaveFile file(m_imageFileName);

    if (!file.open(QIODevice::WriteOnly))
    {
        m_lastError = QStringLiteral("Image konnte nicht zum Schreiben geöffnet werden: %1\n%2").arg(m_imageFileName, file.errorString());
        return false;
    }

    if (file.write(m_imageData) != m_imageData.size())
    {
        m_lastError = QStringLiteral("Fehler beim Schreiben des Images: %1\n%2").arg(m_imageFileName, file.errorString());
        file.cancelWriting();
        return false;
    }

    if (!file.commit())
    {
        m_lastError = QStringLiteral("Image konnte nicht gespeichert werden: %1\n%2").arg(m_imageFileName, file.errorString());
        return false;
    }

    m_imageModified = false;
    return true;
}


int IECFoundryDisk::sectorsOnTrack(const int track)
{
    if (track < 1 || track > 35)
        return 0;

    if (track <= 17)
        return 21;

    if (track <= 24)
        return 19;

    if (track <= 30)
        return 18;

    return 17;
}

int IECFoundryDisk::sectorOffset(const int track, const int sector)
{
    if (track < 1 || track > 35)
        return -1;

    const int sectors = sectorsOnTrack(track);

    if (sector < 0 || sector >= sectors)
        return -1;

    int offset = 0;

    for (int currentTrack = 1; currentTrack < track; ++currentTrack)
        offset += sectorsOnTrack(currentTrack);

    return (offset + sector) * 256;
}

QByteArray IECFoundryDisk::normalizeDiskFileName(QByteArray fileName)
{
    while (!fileName.isEmpty() && (static_cast<quint8>(fileName.back()) == 0xA0 || fileName.back() == ' '))
        fileName.chop(1);

    return fileName.toUpper();
}


bool IECFoundryDisk::readSector(const quint8 track, const quint8 sector, QByteArray& data)
{
    return readSectorInternal(track, sector, data, true);
}


bool IECFoundryDisk::readSectorInternal(
    const quint8 track,
    const quint8 sector,
    QByteArray& data,
    const bool recordAccess)
{
    m_lastError.clear();
    data.clear();

    if (!imageValid())
    {
        m_lastError = QStringLiteral("Es ist kein Disketten-Image geladen.");
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"), track, sector);

        if (recordAccess)
            recordSectorAccess(SectorAccessOperation::Read, track, sector, false, m_lastError);

        return false;
    }

    const int offset = sectorOffset(track, sector);

    if (offset < 0)
    {
        m_lastError = QStringLiteral("Ungültiger Track oder Sektor.");
        setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"), track, sector);

        if (recordAccess)
            recordSectorAccess(SectorAccessOperation::Read, track, sector, false, m_lastError);

        return false;
    }

    constexpr int SectorSize = 256;

    if (offset + SectorSize > m_imageData.size())
    {
        m_lastError = QStringLiteral("Der Sektor liegt außerhalb des Disketten-Images.");
        setDosStatus(21, QByteArrayLiteral("READ ERROR"), track, sector);

        if (recordAccess)
            recordSectorAccess(SectorAccessOperation::Read, track, sector, false, m_lastError);

        return false;
    }

    data = m_imageData.mid(offset, SectorSize);

    if (data.size() != SectorSize)
    {
        data.clear();
        m_lastError = QStringLiteral("Der Sektor konnte nicht vollständig gelesen werden.");
        setDosStatus(21, QByteArrayLiteral("READ ERROR"), track, sector);

        if (recordAccess)
            recordSectorAccess(SectorAccessOperation::Read, track, sector, false, m_lastError);

        return false;
    }

    if (recordAccess)
        recordSectorAccess(SectorAccessOperation::Read, track, sector, true, QString());

    return true;
}


bool IECFoundryDisk::writeSector(const quint8 track, const quint8 sector, const QByteArray& data)
{
    m_lastError.clear();

    if (!imageValid())
    {
        m_lastError = QStringLiteral("Es ist kein Disketten-Image geladen.");
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"), track, sector);
        recordSectorAccess(SectorAccessOperation::Write, track, sector, false, m_lastError);
        return false;
    }

    const int offset = sectorOffset(track, sector);

    if (offset < 0)
    {
        m_lastError = QStringLiteral("Ungültiger Track oder Sektor.");
        setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"), track, sector);
        recordSectorAccess(SectorAccessOperation::Write, track, sector, false, m_lastError);
        return false;
    }

    constexpr int SectorSize = 256;

    if (data.size() != SectorSize)
    {
        m_lastError = QStringLiteral("Der zu schreibende Sektor muss genau 256 Bytes enthalten.");
        setDosStatus(25, QByteArrayLiteral("WRITE ERROR"), track, sector);
        recordSectorAccess(SectorAccessOperation::Write, track, sector, false, m_lastError);
        return false;
    }

    if (offset + SectorSize > m_imageData.size())
    {
        m_lastError = QStringLiteral("Der Sektor liegt außerhalb des Disketten-Images.");
        setDosStatus(25, QByteArrayLiteral("WRITE ERROR"), track, sector);
        recordSectorAccess(SectorAccessOperation::Write, track, sector, false, m_lastError);
        return false;
    }

    m_imageData.replace(offset, SectorSize, data);
    m_imageModified = true;

    setDosStatus(0, QByteArrayLiteral("OK"));
    recordSectorAccess(SectorAccessOperation::Write, track, sector, true, QString());

    return true;
}

bool IECFoundryDisk::createDirectoryProgram(QByteArray& program)
{
    m_lastError.clear();
    program.clear();
    setDosStatus(0, QByteArrayLiteral("OK"));

    if (!imageValid())
    {
        m_lastError = QStringLiteral("Kein Disketten-Image geladen.");
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));
        return false;
    }

    QByteArray bam;

    if (!readSector(18, 0, bam) || bam.size() != 256)
        return false;

    QByteArray header;

    if (!createDirectoryHeader(bam, header))
    {
        m_lastError = QStringLiteral("Der Directory-Header konnte nicht erzeugt werden.");
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"), 18, 0);
        return false;
    }

    program.append(header);

    quint8 track = 18;
    quint8 sector = 1;
    QSet<quint16> visitedSectors;

    while (track != 0)
    {
        const quint16 sectorKey =
            (static_cast<quint16>(track) << 8) | sector;

        if (visitedSectors.contains(sectorKey))
        {
            m_lastError = QStringLiteral("Die Directory-Sektorkette enthält einen Zyklus.");
            setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"), track, sector);
            program.clear();
            return false;
        }

        visitedSectors.insert(sectorKey);

        QByteArray directorySector;

        if (!readSector(track, sector, directorySector) || directorySector.size() != 256)
        {
            program.clear();
            return false;
        }

        for (int entryOffset = 2; entryOffset + 29 < directorySector.size(); entryOffset += 32)
        {
            const quint8 fileType = static_cast<quint8>(directorySector.at(entryOffset));

            if (fileType == 0)
                continue;

            QByteArray entry;

            if (!createDirectoryEntry(directorySector, entryOffset, entry))
            {
                m_lastError = QStringLiteral("Ein Directory-Eintrag konnte nicht erzeugt werden.");
                setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"), track, sector);
                program.clear();
                return false;
            }

            program.append(entry);
        }

        track = static_cast<quint8>(directorySector.at(0));
        sector = static_cast<quint8>(directorySector.at(1));
    }

    quint16 freeBlocks = 0;

    for (int currentTrack = 1; currentTrack <= 35; ++currentTrack)
    {
        if (currentTrack == 18)
            continue;

        const int bamOffset = 4 + ((currentTrack - 1) * 4);
        freeBlocks += static_cast<quint8>(bam.at(bamOffset));
    }

    QByteArray footer;

    if (!createDirectoryFooter(freeBlocks, footer))
    {
        m_lastError = QStringLiteral("Der Directory-Footer konnte nicht erzeugt werden.");
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
        program.clear();
        return false;
    }

    program.append(footer);

    return true;
}

bool IECFoundryDisk::createDirectoryHeader(const QByteArray& bam, QByteArray& header)
{
    header.clear();

    if (bam.size() != 256)
        return false;

    header = QByteArray(32, ' ');

    header[0] = static_cast<char>(0x01);
    header[1] = static_cast<char>(0x04);

    header[2] = static_cast<char>(0x01);
    header[3] = static_cast<char>(0x01);

    header[4] = static_cast<char>(0x00);
    header[5] = static_cast<char>(0x00);

    header[6] = static_cast<char>(0x12);
    header[7] = '"';

    for (int index = 0; index < 16; ++index)
    {
        quint8 value = static_cast<quint8>(bam.at(144 + index));

        if (value == 0xA0)
            value = 0x20;

        header[8 + index] = static_cast<char>(value & 0x7F);
    }

    header[24] = '"';
    header[25] = ' ';

    for (int index = 0; index < 5; ++index)
    {
        quint8 value = static_cast<quint8>(bam.at(162 + index));

        if (value == 0xA0)
            value = 0x20;

        header[26 + index] = static_cast<char>(value & 0x7F);
    }

    header[31] = static_cast<char>(0x00);

    return true;
}


bool IECFoundryDisk::createDirectoryEntry(
    const QByteArray& directorySector,
    const int entryOffset,
    QByteArray& entry)
{
    if (entryOffset < 2 || entryOffset + 29 >= directorySector.size())
        return false;

    const quint8 fileTypeFlags =
        static_cast<quint8>(directorySector.at(entryOffset));

    const quint16 blocks =
        static_cast<quint8>(directorySector.at(entryOffset + 28)) |
        (static_cast<quint16>(
             static_cast<quint8>(directorySector.at(entryOffset + 29))) << 8);

    const QByteArray fileName = directorySector.mid(entryOffset + 3, 16);

    int nameLength = 16;

    for (int index = 0; index < fileName.size(); ++index)
    {
        const quint8 character =
            static_cast<quint8>(fileName.at(index));

        if (character == 0xA0 || character == 0x00 || character == 0x22)
        {
            nameLength = index;
            break;
        }
    }

    entry = QByteArray(32, ' ');
    entry[0] = 0x01;
    entry[1] = 0x01;
    entry[2] = static_cast<char>(blocks & 0xFF);
    entry[3] = static_cast<char>((blocks >> 8) & 0xFF);

    int position = 5;

    if (blocks < 100)
        ++position;

    if (blocks < 10)
        ++position;

    entry[position++] = '"';

    const int nameStart = position;

    for (int index = 0; index < nameLength; ++index)
    {
        const quint8 character =
            static_cast<quint8>(fileName.at(index));

        entry[nameStart + index] =
            static_cast<char>(character & 0x7F);
    }

    entry[nameStart + nameLength] = '"';

    const int typePosition = nameStart + 17;

    if ((fileTypeFlags & 0x80) == 0)
        entry[typePosition] = '*';

    const quint8 type = fileTypeFlags & 0x07;
    const char* typeName = "???";

    switch (type)
    {
    case 0: typeName = "DEL"; break;
    case 1: typeName = "SEQ"; break;
    case 2: typeName = "PRG"; break;
    case 3: typeName = "USR"; break;
    case 4: typeName = "REL"; break;
    default: break;
    }

    entry[typePosition + 1] = typeName[0];
    entry[typePosition + 2] = typeName[1];
    entry[typePosition + 3] = typeName[2];

    if ((fileTypeFlags & 0x40) != 0)
        entry[typePosition + 4] = '<';

    entry[31] = '\0';

    return true;
}

bool IECFoundryDisk::createDirectoryFooter(const quint16 freeBlocks, QByteArray& footer)
{
    footer = QByteArray(32, ' ');

    footer[0] = static_cast<char>(0x01);
    footer[1] = static_cast<char>(0x01);

    footer[2] = static_cast<char>(freeBlocks & 0xFFU);
    footer[3] = static_cast<char>((freeBlocks >> 8) & 0xFFU);

    const QByteArray text = QByteArrayLiteral("BLOCKS FREE.");
    footer.replace(4, text.size(), text);

    footer[29] = static_cast<char>(0x00);
    footer[30] = static_cast<char>(0x00);
    footer[31] = static_cast<char>(0x00);

    return true;
}



void IECFoundryDisk::recordImageEvent(
    const IECDriveImageEvent::Type type,
    const QString& fileName,
    const QString& errorMessage)
{
    IECDriveImageEvent event;
    event.type = type;
    event.fileName = fileName;
    event.errorMessage = errorMessage;

    m_imageEvents.enqueue(event);
}
void IECFoundryDisk::recordSectorAccess(const SectorAccessOperation operation, const quint8 track, const quint8 sector, const bool success, const QString& errorMessage)
{
    SectorAccessStatus status;
    status.operation = operation;
    status.track = track;
    status.sector = sector;
    status.success = success;
    status.errorMessage = errorMessage;

    m_sectorAccessEvents.append(status);
}

QQueue<IECDriveImageEvent> IECFoundryDisk::takeImageEvents()
{
    QQueue<IECDriveImageEvent> events;
    events.swap(m_imageEvents);

    return events;
}
QQueue<IECFoundryDisk::SectorAccessStatus> IECFoundryDisk::takeSectorAccessEvents()
{
    QQueue<SectorAccessStatus> events;
    events.swap(m_sectorAccessEvents);
    return events;
}

bool IECFoundryDisk::openFile(const QByteArray& fileName, FileOpenResult& result)
{
    m_lastError.clear();
    result = FileOpenResult();
    setDosStatus(0, QByteArrayLiteral("OK"));

    if (!imageValid())
    {
        m_lastError = QStringLiteral("Kein Disketten-Image geladen.");
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));
        return false;
    }

    const QByteArray requestedName = normalizeDiskFileName(fileName);

    if (requestedName.isEmpty())
    {
        m_lastError = QStringLiteral("Es wurde kein Dateiname angegeben.");
        setDosStatus(34, QByteArrayLiteral("NO FILE GIVEN"));
        return false;
    }

    quint8 directoryTrack = 18;
    quint8 directorySectorNumber = 1;
    quint8 fileTrack = 0;
    quint8 fileSectorNumber = 0;
    bool fileFound = false;

    QSet<quint16> visitedDirectorySectors;

    while (directoryTrack != 0)
    {
        const quint16 sectorKey =
            (static_cast<quint16>(directoryTrack) << 8) | directorySectorNumber;

        if (visitedDirectorySectors.contains(sectorKey))
        {
            m_lastError = QStringLiteral("Die Directory-Sektorkette enthält einen Zyklus.");
            setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"), directoryTrack, directorySectorNumber);
            return false;
        }

        visitedDirectorySectors.insert(sectorKey);

        QByteArray directorySector;

        if (!readSectorInternal(directoryTrack, directorySectorNumber, directorySector, false))
            return false;

        for (int entryOffset = 2; entryOffset + 29 < directorySector.size(); entryOffset += 32)
        {
            const quint8 fileType = static_cast<quint8>(directorySector.at(entryOffset));

            const quint8 fileTypeId = fileType & 0x07U;

            if (fileTypeId != 1 && fileTypeId != 2)
                continue;

            const QByteArray entryName =
                normalizeDiskFileName(directorySector.mid(entryOffset + 3, 16));

            if (!matchesFileName(requestedName, entryName))
                continue;

            fileTrack = static_cast<quint8>(directorySector.at(entryOffset + 1));
            fileSectorNumber = static_cast<quint8>(directorySector.at(entryOffset + 2));
            fileFound = true;
            break;
        }

        if (fileFound)
            break;

        directoryTrack = static_cast<quint8>(directorySector.at(0));
        directorySectorNumber = static_cast<quint8>(directorySector.at(1));
    }

    if (!fileFound)
    {
        m_lastError = QStringLiteral("PRG-Datei nicht gefunden: %1")
        .arg(QString::fromLatin1(requestedName));
        setDosStatus(62, QByteArrayLiteral("FILE NOT FOUND"));
        return false;
    }

    if (fileTrack == 0)
    {
        if (fileSectorNumber != 0)
        {
            m_lastError = QStringLiteral("Der Directory-Eintrag einer leeren Datei ist ungültig.");
            setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"));
            return false;
        }

        result.empty = true;
        return true;
    }

    const quint8 firstTrack = fileTrack;
    const quint8 firstSector = fileSectorNumber;
    QSet<quint16> visitedFileSectors;
    quint32 fileSize = 0;

    while (fileTrack != 0)
    {
        const quint16 sectorKey =
            (static_cast<quint16>(fileTrack) << 8) | fileSectorNumber;

        if (visitedFileSectors.contains(sectorKey))
        {
            m_lastError = QStringLiteral("Die Dateisektorkette enthält einen Zyklus.");
            setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"), fileTrack, fileSectorNumber);
            return false;
        }

        visitedFileSectors.insert(sectorKey);

        QByteArray fileSectorData;

        if (!readSectorInternal(fileTrack, fileSectorNumber, fileSectorData, false))
            return false;

        const quint8 nextTrack = static_cast<quint8>(fileSectorData.at(0));
        const quint8 nextSector = static_cast<quint8>(fileSectorData.at(1));

        if (nextTrack != 0)
        {
            if (sectorOffset(nextTrack, nextSector) < 0)
            {
                m_lastError = QStringLiteral("Die Dateisektorkette enthält einen ungültigen Folge-Sektor.");
                setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"), nextTrack, nextSector);
                return false;
            }

            fileSize += 254;
        }
        else
        {
            const int payloadSize = static_cast<int>(nextSector) - 1;

            if (payloadSize < 0 || payloadSize > 254)
            {
                m_lastError = QStringLiteral("Der letzte Dateisektor enthält eine ungültige Länge.");
                setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"), fileTrack, fileSectorNumber);
                return false;
            }

            fileSize += static_cast<quint32>(payloadSize);
        }

        fileTrack = nextTrack;
        fileSectorNumber = nextSector;
    }

    if (fileSize < 2)
    {
        m_lastError = QStringLiteral("Die PRG-Datei enthält keine vollständige Ladeadresse.");
        setDosStatus(23, QByteArrayLiteral("READ ERROR"), firstTrack, firstSector);
        return false;
    }

    result.firstTrack = firstTrack;
    result.firstSector = firstSector;

    return true;
}

bool IECFoundryDisk::readFileBlock(
    const quint8 track,
    const quint8 sector,
    FileDataBlock& block)
{
    m_lastError.clear();
    block = FileDataBlock();

    QByteArray sectorData;

    if (!readSector(track, sector, sectorData))
        return false;

    const quint8 nextTrack = static_cast<quint8>(sectorData.at(0));
    const quint8 nextSector = static_cast<quint8>(sectorData.at(1));

    if (nextTrack != 0)
    {
        if (sectorOffset(nextTrack, nextSector) < 0)
        {
            m_lastError = QStringLiteral("Die Dateisektorkette enthält einen ungültigen Folge-Sektor.");
            setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"), nextTrack, nextSector);
            return false;
        }

        block.data = sectorData.mid(2, 254);
        block.isLast = false;
        block.nextTrack = nextTrack;
        block.nextSector = nextSector;
    }
    else
    {
        const int payloadSize = static_cast<int>(nextSector) - 1;

        if (payloadSize < 0 || payloadSize > 254)
        {
            m_lastError = QStringLiteral("Der letzte Dateisektor enthält eine ungültige Länge.");
            setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"), track, sector);
            return false;
        }

        block.data = sectorData.mid(2, payloadSize);
        block.isLast = true;
    }

    return true;
}

bool IECFoundryDisk::matchesFileName(
    const QByteArray& pattern,
    const QByteArray& fileName)
{
    int patternIndex = 0;
    int fileNameIndex = 0;
    int lastWildcardIndex = -1;
    int lastWildcardMatchIndex = 0;

    while (fileNameIndex < fileName.size())
    {
        if (patternIndex < pattern.size() &&
            (pattern.at(patternIndex) == '?' ||
             pattern.at(patternIndex) == fileName.at(fileNameIndex)))
        {
            ++patternIndex;
            ++fileNameIndex;
        }
        else if (patternIndex < pattern.size() &&
                 pattern.at(patternIndex) == '*')
        {
            lastWildcardIndex = patternIndex;
            lastWildcardMatchIndex = fileNameIndex;
            ++patternIndex;
        }
        else if (lastWildcardIndex >= 0)
        {
            patternIndex = lastWildcardIndex + 1;
            ++lastWildcardMatchIndex;
            fileNameIndex = lastWildcardMatchIndex;
        }
        else
        {
            return false;
        }
    }

    while (patternIndex < pattern.size() &&
           pattern.at(patternIndex) == '*')
    {
        ++patternIndex;
    }

    return patternIndex == pattern.size();
}

void IECFoundryDisk::setDosStatus(
    const quint8 code,
    const QByteArray& message,
    const quint8 track,
    const quint8 sector)
{
    m_dosStatusCode = code;
    m_dosStatusMessage = message;
    m_dosStatusTrack = track;
    m_dosStatusSector = sector;
}


QByteArray IECFoundryDisk::dosStatusText() const
{
    QByteArray status;

    status.append(QByteArray::number(static_cast<int>(m_dosStatusCode)).rightJustified(2, '0'));
    status.append(", ");
    status.append(m_dosStatusMessage);
    status.append(',');
    status.append(QByteArray::number(static_cast<int>(m_dosStatusTrack)).rightJustified(2, '0'));
    status.append(',');
    status.append(QByteArray::number(static_cast<int>(m_dosStatusSector)).rightJustified(2, '0'));
    status.append('\r');

    return status;
}


QByteArray IECFoundryDisk::takeDosStatus()
{
    const QByteArray status = dosStatusText();

    setDosStatus(0, QByteArrayLiteral("OK"));

    return status;
}

bool IECFoundryDisk::savePrgFile(
    const QByteArray& fileName,
    const QByteArray& data)
{
    m_lastError.clear();

    if (!imageValid())
    {
        m_lastError = QStringLiteral("Es ist kein Disketten-Image geladen.");
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));
        return false;
    }

    QByteArray normalizedName = normalizeDiskFileName(fileName);

    if (normalizedName.isEmpty() || normalizedName.size() > 16 ||
        data.size() < 2)
    {
        m_lastError = QStringLiteral("Ungültiger Dateiname oder ungültige PRG-Datei.");
        setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return false;
    }

    for (int index = 0; index < normalizedName.size(); ++index)
    {
        const quint8 character = static_cast<quint8>(normalizedName.at(index));

        if (character < 0x20 || character == 0x22 || character == 0x2A ||
            character == 0x3F || character == 0x3A)
        {
            m_lastError = QStringLiteral("Der Dateiname enthält ungültige Zeichen.");
            setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
            return false;
        }
    }

    QByteArray workingImage = m_imageData;

    const int bamOffset = sectorOffset(18, 0);
    const int directoryOffset = sectorOffset(18, 1);

    if (bamOffset < 0 || directoryOffset < 0 ||
        bamOffset + 256 > workingImage.size() ||
        directoryOffset + 256 > workingImage.size())
    {
        m_lastError = QStringLiteral("BAM oder Directory ist ungültig.");
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
        return false;
    }

    QByteArray bam = workingImage.mid(bamOffset, 256);

    quint8 directoryTrack = 18;
    quint8 directorySectorNumber = 1;
    quint8 lastDirectoryTrack = 0;
    quint8 lastDirectorySector = 0;
    int freeDirectoryOffset = -1;

    QSet<quint16> visitedDirectorySectors;

    while (directoryTrack != 0)
    {
        const quint16 sectorKey =
            (static_cast<quint16>(directoryTrack) << 8) | directorySectorNumber;

        if (visitedDirectorySectors.contains(sectorKey))
        {
            m_lastError = QStringLiteral("Die Directory-Sektorkette enthält einen Zyklus.");
            setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"),
                         directoryTrack, directorySectorNumber);
            return false;
        }

        visitedDirectorySectors.insert(sectorKey);

        const int offset = sectorOffset(directoryTrack, directorySectorNumber);

        if (offset < 0 || offset + 256 > workingImage.size())
        {
            m_lastError = QStringLiteral("Ungültiger Directory-Sektor.");
            setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"),
                         directoryTrack, directorySectorNumber);
            return false;
        }

        const QByteArray directorySector = workingImage.mid(offset, 256);

        for (int entryOffset = 2; entryOffset + 29 < 256; entryOffset += 32)
        {
            const quint8 fileType =
                static_cast<quint8>(directorySector.at(entryOffset));

            if (fileType == 0)
            {
                if (freeDirectoryOffset < 0)
                    freeDirectoryOffset = offset + entryOffset;

                continue;
            }

            const QByteArray existingName =
                normalizeDiskFileName(directorySector.mid(entryOffset + 3, 16));

            if (existingName == normalizedName)
            {
                m_lastError = QStringLiteral("Die Datei existiert bereits.");
                setDosStatus(63, QByteArrayLiteral("FILE EXISTS"));
                return false;
            }
        }

        lastDirectoryTrack = directoryTrack;
        lastDirectorySector = directorySectorNumber;

        directoryTrack = static_cast<quint8>(directorySector.at(0));
        directorySectorNumber = static_cast<quint8>(directorySector.at(1));
    }

    QList<QPair<quint8, quint8>> allocatedSectors;

    const int requiredSectorCount = (data.size() + 253) / 254;

    for (int sectorIndex = 0; sectorIndex < requiredSectorCount; ++sectorIndex)
    {
        bool sectorFound = false;

        for (int track = 1; track <= 35 && !sectorFound; ++track)
        {
            if (track == 18)
                continue;

            const int trackBamOffset = 4 + ((track - 1) * 4);

            if (trackBamOffset + 3 >= bam.size())
                continue;

            for (int sector = 0; sector < sectorsOnTrack(track); ++sector)
            {
                const int bitmapByte = trackBamOffset + 1 + (sector / 8);
                const quint8 bitmap =
                    static_cast<quint8>(bam.at(bitmapByte));
                const quint8 mask =
                    static_cast<quint8>(1U << (sector % 8));

                if ((bitmap & mask) == 0)
                    continue;

                bam[bitmapByte] =
                    static_cast<char>(bitmap & static_cast<quint8>(~mask));

                const quint8 freeCount =
                    static_cast<quint8>(bam.at(trackBamOffset));

                if (freeCount == 0)
                {
                    m_lastError = QStringLiteral("Ungültige BAM: freier Sektor ohne freien Zähler.");
                    setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
                    return false;
                }

                bam[trackBamOffset] = static_cast<char>(freeCount - 1);

                allocatedSectors.append(qMakePair(
                    static_cast<quint8>(track),
                    static_cast<quint8>(sector)));

                sectorFound = true;
                break;
            }
        }

        if (!sectorFound)
        {
            m_lastError = QStringLiteral("Die Disk ist voll.");
            setDosStatus(72, QByteArrayLiteral("DISK FULL"));
            return false;
        }
    }

    if (freeDirectoryOffset < 0)
    {
        bool directorySectorFound = false;
        quint8 newDirectoryTrack = 0;
        quint8 newDirectorySector = 0;

        for (int track = 1; track <= 35 && !directorySectorFound; ++track)
        {
            if (track == 18)
                continue;

            const int trackBamOffset = 4 + ((track - 1) * 4);

            for (int sector = 0; sector < sectorsOnTrack(track); ++sector)
            {
                const int bitmapByte = trackBamOffset + 1 + (sector / 8);
                const quint8 bitmap =
                    static_cast<quint8>(bam.at(bitmapByte));
                const quint8 mask =
                    static_cast<quint8>(1U << (sector % 8));

                if ((bitmap & mask) == 0)
                    continue;

                bam[bitmapByte] =
                    static_cast<char>(bitmap & static_cast<quint8>(~mask));

                const quint8 freeCount =
                    static_cast<quint8>(bam.at(trackBamOffset));

                if (freeCount == 0)
                {
                    m_lastError = QStringLiteral("Ungültige BAM.");
                    setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
                    return false;
                }

                bam[trackBamOffset] = static_cast<char>(freeCount - 1);

                newDirectoryTrack = static_cast<quint8>(track);
                newDirectorySector = static_cast<quint8>(sector);
                directorySectorFound = true;
                break;
            }
        }

        if (!directorySectorFound)
        {
            m_lastError = QStringLiteral("Kein Platz für einen Directory-Sektor.");
            setDosStatus(72, QByteArrayLiteral("DISK FULL"));
            return false;
        }

        const int previousOffset =
            sectorOffset(lastDirectoryTrack, lastDirectorySector);
        const int newOffset =
            sectorOffset(newDirectoryTrack, newDirectorySector);

        if (previousOffset < 0 || newOffset < 0)
            return false;

        workingImage[previousOffset] = static_cast<char>(newDirectoryTrack);
        workingImage[previousOffset + 1] = static_cast<char>(newDirectorySector);

        QByteArray newDirectory(256, '\0');
        newDirectory[0] = 0;
        newDirectory[1] = static_cast<char>(0xFF);

        workingImage.replace(newOffset, 256, newDirectory);
        freeDirectoryOffset = newOffset + 2;
    }

    int dataPosition = 0;

    for (int sectorIndex = 0; sectorIndex < allocatedSectors.size(); ++sectorIndex)
    {
        const quint8 track = allocatedSectors.at(sectorIndex).first;
        const quint8 sector = allocatedSectors.at(sectorIndex).second;

        const int offset = sectorOffset(track, sector);

        if (offset < 0 || offset + 256 > workingImage.size())
            return false;

        QByteArray sectorData(256, '\0');

        const int remaining = data.size() - dataPosition;
        const int payloadSize = qMin(254, remaining);

        if (sectorIndex + 1 < allocatedSectors.size())
        {
            sectorData[0] =
                static_cast<char>(allocatedSectors.at(sectorIndex + 1).first);
            sectorData[1] =
                static_cast<char>(allocatedSectors.at(sectorIndex + 1).second);
        }
        else
        {
            sectorData[0] = 0;
            sectorData[1] = static_cast<char>(payloadSize + 1);
        }

        sectorData.replace(2, payloadSize, data.mid(dataPosition, payloadSize));
        dataPosition += payloadSize;

        workingImage.replace(offset, 256, sectorData);
    }

    QByteArray directoryEntry(30, static_cast<char>(0x00));

    for (int index = 0; index < 16; ++index)
        directoryEntry[3 + index] = static_cast<char>(0xA0);

    directoryEntry[0] = static_cast<char>(0x82);
    directoryEntry[1] = static_cast<char>(allocatedSectors.first().first);
    directoryEntry[2] = static_cast<char>(allocatedSectors.first().second);

    for (int index = 0; index < normalizedName.size(); ++index)
        directoryEntry[3 + index] = normalizedName.at(index);

    const quint16 blockCount =
        static_cast<quint16>(allocatedSectors.size());

    directoryEntry[28] = static_cast<char>(blockCount & 0xFF);
    directoryEntry[29] = static_cast<char>((blockCount >> 8) & 0xFF);

    workingImage.replace(freeDirectoryOffset, 30, directoryEntry);
    workingImage.replace(bamOffset, 256, bam);

    m_imageData = workingImage;
    m_imageModified = true;

    for (int sectorIndex = 0; sectorIndex < allocatedSectors.size(); ++sectorIndex)
    {
        recordSectorAccess(
            SectorAccessOperation::Write,
            allocatedSectors.at(sectorIndex).first,
            allocatedSectors.at(sectorIndex).second,
            true,
            QString());
    }

    setDosStatus(0, QByteArrayLiteral("OK"));
    return true;
}

bool IECFoundryDisk::beginFileWrite(
    const quint8 channel,
    const QByteArray& fileName,
    const bool sequential,
    const bool replaceExisting)
{
    m_lastError.clear();

    if (!imageValid())
    {
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));
        return false;
    }

    if (channel >= 15 || m_fileWriteStates.size() >= 4 ||
        m_fileWriteStates.contains(channel))
    {
        setDosStatus(70, QByteArrayLiteral("NO CHANNEL"));
        return false;
    }

    const QByteArray normalizedName = normalizeDiskFileName(fileName);

    if (normalizedName.isEmpty() || normalizedName.size() > 16)
    {
        setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return false;
    }

    for (int index = 0; index < normalizedName.size(); ++index)
    {
        const quint8 character =
            static_cast<quint8>(normalizedName.at(index));

        if (character < 0x20 || character == 0x22 ||
            character == 0x2A || character == 0x3F ||
            character == 0x3A)
        {
            setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
            return false;
        }
    }

    for (QHash<quint8, FileWriteState>::const_iterator iterator =
         m_fileWriteStates.constBegin();
         iterator != m_fileWriteStates.constEnd();
         ++iterator)
    {
        if (iterator.value().fileName == normalizedName)
        {
            setDosStatus(63, QByteArrayLiteral("FILE EXISTS"));
            return false;
        }
    }

    FileWriteState state;
    state.fileName = normalizedName;
    state.sequential = sequential;

    if (fileNameExists(normalizedName))
    {
        if (!replaceExisting)
        {
            setDosStatus(63, QByteArrayLiteral("FILE EXISTS"));
            return false;
        }

        if (!findExistingFileEntry(
                normalizedName,
                state.replacedDirectoryEntryPosition,
                state.replacedSectors))
        {
            setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
            return false;
        }

        state.replacingExisting = true;
    }

    m_fileWriteStates.insert(channel, state);

    setDosStatus(0, QByteArrayLiteral("OK"));
    return true;
}

bool IECFoundryDisk::allocateWriteSector(quint8& track, quint8& sector)
{
    const int bamOffset = sectorOffset(18, 0);

    if (bamOffset < 0 || bamOffset + 256 > m_imageData.size())
    {
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
        return false;
    }

    QByteArray bam = m_imageData.mid(bamOffset, 256);

    for (int currentTrack = 1; currentTrack <= 35; ++currentTrack)
    {
        if (currentTrack == 18)
            continue;

        const int trackBamOffset = 4 + ((currentTrack - 1) * 4);

        if (trackBamOffset + 3 >= bam.size())
            continue;

        for (int currentSector = 0; currentSector < sectorsOnTrack(currentTrack); ++currentSector)
        {
            const int bitmapByte = trackBamOffset + 1 + (currentSector / 8);
            const quint8 bitmap = static_cast<quint8>(bam.at(bitmapByte));
            const quint8 mask = static_cast<quint8>(1U << (currentSector % 8));

            if ((bitmap & mask) == 0)
                continue;

            const quint8 freeCount = static_cast<quint8>(bam.at(trackBamOffset));

            if (freeCount == 0)
            {
                setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
                return false;
            }

            bam[bitmapByte] = static_cast<char>(bitmap & static_cast<quint8>(~mask));
            bam[trackBamOffset] = static_cast<char>(freeCount - 1);

            m_imageData.replace(bamOffset, 256, bam);
            m_imageModified = true;

            track = static_cast<quint8>(currentTrack);
            sector = static_cast<quint8>(currentSector);

            return true;
        }
    }

    setDosStatus(72, QByteArrayLiteral("DISK FULL"));
    return false;
}


bool IECFoundryDisk::writeFileWriteSector(const FileWriteState& state, const quint8 nextTrack, const quint8 nextSector, const bool last)
{
    if (state.sectors.isEmpty() || state.buffer.isEmpty() || state.buffer.size() > 254)
        return false;

    const quint8 track = state.sectors.last().first;
    const quint8 sector = state.sectors.last().second;
    const int offset = sectorOffset(track, sector);

    if (offset < 0 || offset + 256 > m_imageData.size())
    {
        setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"), track, sector);
        return false;
    }

    QByteArray sectorData(256, '\0');

    sectorData[0] = static_cast<char>(last ? 0 : nextTrack);
    sectorData[1] = static_cast<char>(last ? state.buffer.size() + 1 : nextSector);
    sectorData.replace(2, state.buffer.size(), state.buffer);

    m_imageData.replace(offset, 256, sectorData);
    m_imageModified = true;

    recordSectorAccess(SectorAccessOperation::Write, track, sector, true, QString());

    return true;
}


bool IECFoundryDisk::appendFileWriteData(const quint8 channel, const QByteArray& data)
{
    if (!m_fileWriteStates.contains(channel))
    {
        setDosStatus(70, QByteArrayLiteral("NO CHANNEL"));
        return false;
    }

    FileWriteState& state = m_fileWriteStates[channel];

    for (int index = 0; index < data.size(); ++index)
    {
        if (state.buffer.size() == 254)
        {
            quint8 nextTrack = 0;
            quint8 nextSector = 0;

            if (!allocateWriteSector(nextTrack, nextSector))
            {
                cancelFileWrite(channel);
                return false;
            }

            if (!writeFileWriteSector(state, nextTrack, nextSector, false))
            {
                cancelFileWrite(channel);
                return false;
            }

            state.buffer.clear();
            state.sectors.append(qMakePair(nextTrack, nextSector));
        }
        else if (state.sectors.isEmpty())
        {
            quint8 track = 0;
            quint8 sector = 0;

            if (!allocateWriteSector(track, sector))
            {
                cancelFileWrite(channel);
                return false;
            }

            state.sectors.append(qMakePair(track, sector));
        }

        state.buffer.append(data.at(index));
        ++state.dataSize;
    }

    return true;
}


bool IECFoundryDisk::fileNameExists(const QByteArray& fileName) const
{
    quint8 directoryTrack = 18;
    quint8 directorySector = 1;
    QSet<quint16> visited;

    while (directoryTrack != 0)
    {
        const quint16 key = (static_cast<quint16>(directoryTrack) << 8) | directorySector;

        if (visited.contains(key))
            return true;

        visited.insert(key);

        const int offset = sectorOffset(directoryTrack, directorySector);

        if (offset < 0 || offset + 256 > m_imageData.size())
            return true;

        const QByteArray directory = m_imageData.mid(offset, 256);

        for (int entryOffset = 2; entryOffset + 29 < 256; entryOffset += 32)
        {
            if (static_cast<quint8>(directory.at(entryOffset)) == 0)
                continue;

            const QByteArray existingName =
                normalizeDiskFileName(directory.mid(entryOffset + 3, 16));

            if (existingName == fileName)
                return true;
        }

        directoryTrack = static_cast<quint8>(directory.at(0));
        directorySector = static_cast<quint8>(directory.at(1));
    }

    return false;
}

bool IECFoundryDisk::findDirectoryEntryPosition(int& entryPosition)
{
    entryPosition = -1;

    if (!imageValid())
    {
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));
        return false;
    }

    quint8 directoryTrack = 18;
    quint8 directorySector = 1;

    quint8 lastDirectoryTrack = 0;
    quint8 lastDirectorySector = 0;

    QSet<quint16> visitedDirectorySectors;

    while (directoryTrack != 0)
    {
        if (directoryTrack != 18 ||
            directorySector == 0 ||
            directorySector >= sectorsOnTrack(directoryTrack))
        {
            setDosStatus(
                71,
                QByteArrayLiteral("DIRECTORY ERROR"),
                directoryTrack,
                directorySector);
            return false;
        }

        const quint16 directoryKey =
            (static_cast<quint16>(directoryTrack) << 8) |
            directorySector;

        if (visitedDirectorySectors.contains(directoryKey))
        {
            setDosStatus(
                71,
                QByteArrayLiteral("DIRECTORY ERROR"),
                directoryTrack,
                directorySector);
            return false;
        }

        visitedDirectorySectors.insert(directoryKey);

        const int directoryOffset =
            sectorOffset(directoryTrack, directorySector);

        if (directoryOffset < 0 ||
            directoryOffset + 256 > m_imageData.size())
        {
            setDosStatus(
                71,
                QByteArrayLiteral("DIRECTORY ERROR"),
                directoryTrack,
                directorySector);
            return false;
        }

        const QByteArray directory =
            m_imageData.mid(directoryOffset, 256);

        for (int currentOffset = 2;
             currentOffset + 29 < 256;
             currentOffset += 32)
        {
            if (static_cast<quint8>(directory.at(currentOffset)) == 0)
            {
                entryPosition = directoryOffset + currentOffset;
                return true;
            }
        }

        lastDirectoryTrack = directoryTrack;
        lastDirectorySector = directorySector;

        directoryTrack =
            static_cast<quint8>(directory.at(0));

        directorySector =
            static_cast<quint8>(directory.at(1));
    }

    if (lastDirectoryTrack != 18 ||
        lastDirectorySector == 0)
    {
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
        return false;
    }

    // Die vorhandene Directory-Kette ist vollständig belegt.
    // Jetzt wird ein weiterer Sektor auf Track 18 gesucht.
    const int bamOffset = sectorOffset(18, 0);
    const int lastDirectoryOffset =
        sectorOffset(lastDirectoryTrack, lastDirectorySector);

    if (bamOffset < 0 ||
        lastDirectoryOffset < 0 ||
        bamOffset + 256 > m_imageData.size() ||
        lastDirectoryOffset + 256 > m_imageData.size())
    {
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
        return false;
    }

    QByteArray bam =
        m_imageData.mid(bamOffset, 256);

    const int trackBamOffset =
        4 + ((18 - 1) * 4);

    if (trackBamOffset + 3 >= bam.size())
    {
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
        return false;
    }

    const quint8 freeCount =
        static_cast<quint8>(bam.at(trackBamOffset));

    if (freeCount == 0)
    {
        setDosStatus(72, QByteArrayLiteral("DISK FULL"));
        return false;
    }

    quint8 newDirectorySector = 0;

    // Sektor 0 enthält die BAM, Sektor 1 ist das erste Directory.
    // Freie Directory-Sektoren liegen daher zwischen 2 und 18.
    for (quint8 sector = 2; sector < sectorsOnTrack(18); ++sector)
    {
        const int bitmapByte =
            trackBamOffset + 1 + (sector / 8);

        const quint8 bitmap =
            static_cast<quint8>(bam.at(bitmapByte));

        const quint8 mask =
            static_cast<quint8>(1U << (sector % 8));

        if ((bitmap & mask) != 0)
        {
            newDirectorySector = sector;
            break;
        }
    }

    if (newDirectorySector == 0)
    {
        setDosStatus(72, QByteArrayLiteral("DISK FULL"));
        return false;
    }

    // Den neuen Directory-Sektor in der BAM reservieren.
    const int newDirectoryBitmapByte =
        trackBamOffset + 1 + (newDirectorySector / 8);

    const quint8 newDirectoryMask =
        static_cast<quint8>(1U << (newDirectorySector % 8));

    bam[newDirectoryBitmapByte] =
        static_cast<char>(
            static_cast<quint8>(bam.at(newDirectoryBitmapByte)) &
            static_cast<quint8>(~newDirectoryMask));

    bam[trackBamOffset] =
        static_cast<char>(freeCount - 1);

    // Den bisherigen letzten Directory-Sektor verknüpfen.
    QByteArray lastDirectory =
        m_imageData.mid(lastDirectoryOffset, 256);

    lastDirectory[0] = static_cast<char>(18);
    lastDirectory[1] = static_cast<char>(newDirectorySector);

    // Neuen Directory-Sektor vollständig initialisieren.
    QByteArray newDirectory(256, '\0');

    newDirectory[0] = 0;
    newDirectory[1] = static_cast<char>(0xFF);

    const int newDirectoryOffset =
        sectorOffset(18, newDirectorySector);

    if (newDirectoryOffset < 0 ||
        newDirectoryOffset + 256 > m_imageData.size())
    {
        setDosStatus(
            71,
            QByteArrayLiteral("DIRECTORY ERROR"),
            18,
            newDirectorySector);
        return false;
    }

    // Alle drei Änderungen erst nach erfolgreicher Vorbereitung
    // in das Image übernehmen.
    m_imageData.replace(bamOffset, 256, bam);

    m_imageData.replace(
        lastDirectoryOffset,
        256,
        lastDirectory);

    m_imageData.replace(
        newDirectoryOffset,
        256,
        newDirectory);

    m_imageModified = true;

    entryPosition = newDirectoryOffset + 2;

    return true;
}

bool IECFoundryDisk::releaseFileWriteSectors(
    const FileWriteState& state)
{
    return releaseDiskSectors(state.sectors);
}

void IECFoundryDisk::cancelFileWrite(const quint8 channel)
{
    if (!m_fileWriteStates.contains(channel))
        return;

    const FileWriteState state = m_fileWriteStates.take(channel);

    releaseFileWriteSectors(state);
}


bool IECFoundryDisk::finishFileWrite(const quint8 channel)
{
    if (!m_fileWriteStates.contains(channel))
    {
        setDosStatus(70, QByteArrayLiteral("NO CHANNEL"));
        return false;
    }

    FileWriteState state = m_fileWriteStates.value(channel);

    if (!state.sequential && state.dataSize < 2)
    {
        setDosStatus(25, QByteArrayLiteral("WRITE ERROR"));
        cancelFileWrite(channel);
        return false;
    }

    if (!state.buffer.isEmpty())
    {
        if (!writeFileWriteSector(state, 0, 0, true))
        {
            cancelFileWrite(channel);
            return false;
        }
    }

    int directoryEntryPosition = state.replacedDirectoryEntryPosition;

    if (!state.replacingExisting)
    {
        if (!findDirectoryEntryPosition(directoryEntryPosition))
        {
            cancelFileWrite(channel);
            return false;
        }
    }

    if (directoryEntryPosition < 0 ||
        directoryEntryPosition + 30 > m_imageData.size())
    {
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
        cancelFileWrite(channel);
        return false;
    }

    QByteArray directoryEntry(30, static_cast<char>(0x00));

    for (int index = 0; index < 16; ++index)
        directoryEntry[3 + index] = static_cast<char>(0xA0);

    directoryEntry[0] =
        static_cast<char>(state.sequential ? 0x81 : 0x82);

    if (!state.sectors.isEmpty())
    {
        directoryEntry[1] =
            static_cast<char>(state.sectors.first().first);

        directoryEntry[2] =
            static_cast<char>(state.sectors.first().second);
    }
    else
    {
        directoryEntry[1] = 0;
        directoryEntry[2] = 0;
    }

    for (int index = 0; index < state.fileName.size(); ++index)
        directoryEntry[3 + index] = state.fileName.at(index);

    const quint16 blockCount =
        static_cast<quint16>(state.sectors.size());

    directoryEntry[28] =
        static_cast<char>(blockCount & 0xFF);

    directoryEntry[29] =
        static_cast<char>((blockCount >> 8) & 0xFF);

    if (state.replacingExisting)
    {
        if (!releaseDiskSectors(state.replacedSectors))
        {
            setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
            cancelFileWrite(channel);
            return false;
        }
    }

    m_imageData.replace(directoryEntryPosition, 30, directoryEntry);
    m_imageModified = true;

    m_fileWriteStates.remove(channel);

    setDosStatus(0, QByteArrayLiteral("OK"));
    return true;
}

bool IECFoundryDisk::findExistingFileEntry(
    const QByteArray& fileName,
    int& directoryEntryPosition,
    QList<QPair<quint8, quint8>>& sectors) const
{
    directoryEntryPosition = -1;
    sectors.clear();

    quint8 directoryTrack = 18;
    quint8 directorySector = 1;

    QSet<quint16> visitedDirectorySectors;

    while (directoryTrack != 0)
    {
        const quint16 directoryKey =
            (static_cast<quint16>(directoryTrack) << 8) |
            directorySector;

        if (visitedDirectorySectors.contains(directoryKey))
            return false;

        visitedDirectorySectors.insert(directoryKey);

        const int directoryOffset =
            sectorOffset(directoryTrack, directorySector);

        if (directoryOffset < 0 ||
            directoryOffset + 256 > m_imageData.size())
        {
            return false;
        }

        const QByteArray directory =
            m_imageData.mid(directoryOffset, 256);

        for (int entryOffset = 2;
             entryOffset + 29 < 256;
             entryOffset += 32)
        {
            if (static_cast<quint8>(directory.at(entryOffset)) == 0)
                continue;

            const QByteArray existingName =
                normalizeDiskFileName(directory.mid(entryOffset + 3, 16));

            if (existingName != fileName)
                continue;

            directoryEntryPosition = directoryOffset + entryOffset;

            quint8 track =
                static_cast<quint8>(directory.at(entryOffset + 1));

            quint8 sector =
                static_cast<quint8>(directory.at(entryOffset + 2));

            QSet<quint16> visitedFileSectors;

            while (track != 0)
            {
                if (track > 35 || sector >= sectorsOnTrack(track))
                    return false;

                const quint16 sectorKey =
                    (static_cast<quint16>(track) << 8) | sector;

                if (visitedFileSectors.contains(sectorKey))
                    return false;

                visitedFileSectors.insert(sectorKey);

                const int offset = sectorOffset(track, sector);

                if (offset < 0 || offset + 256 > m_imageData.size())
                    return false;

                sectors.append(qMakePair(track, sector));

                const QByteArray dataSector =
                    m_imageData.mid(offset, 256);

                track = static_cast<quint8>(dataSector.at(0));
                sector = static_cast<quint8>(dataSector.at(1));
            }

            return true;
        }

        directoryTrack = static_cast<quint8>(directory.at(0));
        directorySector = static_cast<quint8>(directory.at(1));
    }

    return false;
}

bool IECFoundryDisk::releaseDiskSectors(
    const QList<QPair<quint8, quint8>>& sectors)
{
    if (sectors.isEmpty())
        return true;

    const int bamOffset = sectorOffset(18, 0);

    if (bamOffset < 0 || bamOffset + 256 > m_imageData.size())
        return false;

    QByteArray bam = m_imageData.mid(bamOffset, 256);

    for (const QPair<quint8, quint8>& allocated : sectors)
    {
        const int track = allocated.first;
        const int sector = allocated.second;

        if (track < 1 || track > 35 || track == 18 ||
            sector >= sectorsOnTrack(track))
        {
            return false;
        }

        const int trackBamOffset = 4 + ((track - 1) * 4);

        if (trackBamOffset + 3 >= bam.size())
            return false;

        const int bitmapByte =
            trackBamOffset + 1 + (sector / 8);

        const quint8 mask =
            static_cast<quint8>(1U << (sector % 8));

        const quint8 bitmap =
            static_cast<quint8>(bam.at(bitmapByte));

        if ((bitmap & mask) == 0)
        {
            bam[bitmapByte] =
                static_cast<char>(bitmap | mask);

            const quint8 freeCount =
                static_cast<quint8>(bam.at(trackBamOffset));

            if (freeCount < sectorsOnTrack(track))
            {
                bam[trackBamOffset] =
                    static_cast<char>(freeCount + 1);
            }
        }
    }

    m_imageData.replace(bamOffset, 256, bam);
    m_imageModified = true;

    return true;
}

bool IECFoundryDisk::findRelativeFileEntry(
    const QByteArray& fileName,
    int& directoryEntryPosition,
    QByteArray& directoryEntry) const
{
    directoryEntryPosition = -1;
    directoryEntry.clear();

    const QByteArray requestedName = normalizeDiskFileName(fileName);

    quint8 directoryTrack = 18;
    quint8 directorySector = 1;
    QSet<quint16> visited;

    while (directoryTrack != 0)
    {
        const quint16 key =
            (static_cast<quint16>(directoryTrack) << 8) | directorySector;

        if (visited.contains(key))
            return false;

        visited.insert(key);

        const int offset = sectorOffset(directoryTrack, directorySector);

        if (offset < 0 || offset + 256 > m_imageData.size())
            return false;

        const QByteArray sector = m_imageData.mid(offset, 256);

        for (int entryOffset = 2; entryOffset + 29 < 256; entryOffset += 32)
        {
            const quint8 fileType =
                static_cast<quint8>(sector.at(entryOffset));

            if ((fileType & 0x07U) != 4)
                continue;

            const QByteArray existingName =
                normalizeDiskFileName(sector.mid(entryOffset + 3, 16));

            if (!matchesFileName(requestedName, existingName))
                continue;

            directoryEntryPosition = offset + entryOffset;
            directoryEntry = sector.mid(entryOffset, 30);
            return true;
        }

        directoryTrack = static_cast<quint8>(sector.at(0));
        directorySector = static_cast<quint8>(sector.at(1));
    }

    return false;
}


bool IECFoundryDisk::loadRelativeFileLayout(
    const QByteArray& directoryEntry,
    QList<QPair<quint8, quint8>>& sideSectors,
    QList<QPair<quint8, quint8>>& dataSectors) const
{
    sideSectors.clear();
    dataSectors.clear();

    if (directoryEntry.size() != 30 ||
        (static_cast<quint8>(directoryEntry.at(0)) & 0x07U) != 4)
    {
        return false;
    }

    quint8 track = static_cast<quint8>(directoryEntry.at(19));
    quint8 sector = static_cast<quint8>(directoryEntry.at(20));

    if (track == 0)
        return false;

    QSet<quint16> visitedSideSectors;

    while (track != 0)
    {
        if (track > 35 || sector >= sectorsOnTrack(track))
            return false;

        const quint16 key =
            (static_cast<quint16>(track) << 8) | sector;

        if (visitedSideSectors.contains(key))
            return false;

        visitedSideSectors.insert(key);

        const int offset = sectorOffset(track, sector);

        if (offset < 0 || offset + 256 > m_imageData.size())
            return false;

        const QByteArray sideData = m_imageData.mid(offset, 256);

        if (static_cast<quint8>(sideData.at(2)) != sideSectors.size())
            return false;

        sideSectors.append(qMakePair(track, sector));

        const quint8 nextTrack = static_cast<quint8>(sideData.at(0));
        const quint8 nextSector = static_cast<quint8>(sideData.at(1));

        track = nextTrack;
        sector = nextSector;
    }

    for (const QPair<quint8, quint8>& sideSector : sideSectors)
    {
        const int offset = sectorOffset(sideSector.first, sideSector.second);
        const QByteArray sideData = m_imageData.mid(offset, 256);

        for (int index = 0; index < 120; ++index)
        {
            const quint8 dataTrack =
                static_cast<quint8>(sideData.at(16 + index * 2));

            const quint8 dataSector =
                static_cast<quint8>(sideData.at(17 + index * 2));

            if (dataTrack == 0)
            {
                if (dataSector != 0)
                    return false;

                break;
            }

            if (dataTrack > 35 ||
                dataSector >= sectorsOnTrack(dataTrack))
            {
                return false;
            }

            dataSectors.append(qMakePair(dataTrack, dataSector));
        }
    }

    return true;
}

bool IECFoundryDisk::writeRelativeSideSectors(
    const QList<QPair<quint8, quint8>>& sideSectors,
    const QList<QPair<quint8, quint8>>& dataSectors,
    const quint8 recordLength)
{
    if (sideSectors.isEmpty() || sideSectors.size() > 6)
        return false;

    for (int sideIndex = 0; sideIndex < sideSectors.size(); ++sideIndex)
    {
        const QPair<quint8, quint8>& position = sideSectors.at(sideIndex);
        const int offset = sectorOffset(position.first, position.second);

        if (offset < 0 || offset + 256 > m_imageData.size())
            return false;

        QByteArray sideData(256, '\0');

        if (sideIndex + 1 < sideSectors.size())
        {
            sideData[0] = static_cast<char>(sideSectors.at(sideIndex + 1).first);
            sideData[1] = static_cast<char>(sideSectors.at(sideIndex + 1).second);
        }

        sideData[2] = static_cast<char>(sideIndex);
        sideData[3] = static_cast<char>(recordLength);

        for (int index = 0; index < sideSectors.size(); ++index)
        {
            sideData[4 + index * 2] =
                static_cast<char>(sideSectors.at(index).first);

            sideData[5 + index * 2] =
                static_cast<char>(sideSectors.at(index).second);
        }

        const int firstDataIndex = sideIndex * 120;

        for (int index = 0; index < 120; ++index)
        {
            const int dataIndex = firstDataIndex + index;

            if (dataIndex >= dataSectors.size())
                break;

            sideData[16 + index * 2] =
                static_cast<char>(dataSectors.at(dataIndex).first);

            sideData[17 + index * 2] =
                static_cast<char>(dataSectors.at(dataIndex).second);
        }

        m_imageData.replace(offset, 256, sideData);
        m_imageModified = true;

        recordSectorAccess(
            SectorAccessOperation::Write,
            position.first,
            position.second,
            true,
            QString());
    }

    return true;
}

bool IECFoundryDisk::ensureRelativeDataSectors(
    const int directoryEntryPosition,
    QByteArray& directoryEntry,
    const quint16 requiredDataSectorCount,
    QList<QPair<quint8, quint8>>& sideSectors,
    QList<QPair<quint8, quint8>>& dataSectors)
{
    if (requiredDataSectorCount > 720 ||
        directoryEntryPosition < 0 ||
        directoryEntryPosition + 30 > m_imageData.size() ||
        directoryEntry.size() < 30)
    {
        setDosStatus(72, QByteArrayLiteral("DISK FULL"));
        return false;
    }

    const int requiredSideSectorCount =
        (requiredDataSectorCount + 119) / 120;

    while (sideSectors.size() < requiredSideSectorCount)
    {
        quint8 track = 0;
        quint8 sector = 0;

        if (!allocateWriteSector(track, sector))
            return false;

        sideSectors.append(qMakePair(track, sector));
    }

    while (dataSectors.size() < requiredDataSectorCount)
    {
        quint8 track = 0;
        quint8 sector = 0;

        if (!allocateWriteSector(track, sector))
            return false;

        dataSectors.append(qMakePair(track, sector));

        const int offset = sectorOffset(track, sector);
        if (offset < 0 || offset + 256 > m_imageData.size())
            return false;

        m_imageData.replace(offset, 256, QByteArray(256, '\0'));
        m_imageModified = true;
    }

    const quint8 recordLength =
        static_cast<quint8>(directoryEntry.at(21));

    if (!writeRelativeSideSectors(sideSectors, dataSectors, recordLength))
        return false;

    if (!dataSectors.isEmpty())
    {
        directoryEntry[1] = static_cast<char>(dataSectors.first().first);
        directoryEntry[2] = static_cast<char>(dataSectors.first().second);
    }

    directoryEntry[19] = static_cast<char>(sideSectors.first().first);
    directoryEntry[20] = static_cast<char>(sideSectors.first().second);

    const quint16 blockCount =
        static_cast<quint16>(sideSectors.size() + dataSectors.size());

    directoryEntry[28] = static_cast<char>(blockCount & 0xFF);
    directoryEntry[29] = static_cast<char>((blockCount >> 8) & 0xFF);

    m_imageData.replace(directoryEntryPosition, 30, directoryEntry);
    m_imageModified = true;

    return true;
}


bool IECFoundryDisk::openRelativeFile(
    const QByteArray& fileName,
    const quint8 requestedRecordLength,
    RelativeFileInfo& result)
{
    m_lastError.clear();
    result = RelativeFileInfo();

    if (!imageValid())
    {
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));
        return false;
    }

    if (requestedRecordLength > 254)
    {
        setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return false;
    }

    int directoryEntryPosition = -1;
    QByteArray directoryEntry;

    if (!findRelativeFileEntry(fileName, directoryEntryPosition, directoryEntry))
    {
        if (fileNameExists(normalizeDiskFileName(fileName)))
        {
            setDosStatus(64, QByteArrayLiteral("FILE TYPE MISMATCH"));
            return false;
        }

        // Ohne Record-Länge darf keine neue REL-Datei angelegt werden.
        if (requestedRecordLength == 0)
        {
            setDosStatus(62, QByteArrayLiteral("FILE NOT FOUND"));
            return false;
        }

        if (!findDirectoryEntryPosition(directoryEntryPosition))
            return false;

        quint8 sideTrack = 0;
        quint8 sideSector = 0;

        if (!allocateWriteSector(sideTrack, sideSector))
            return false;

        directoryEntry = QByteArray(30, static_cast<char>(0xA0));
        directoryEntry[0] = static_cast<char>(0x84);
        directoryEntry[1] = 0;
        directoryEntry[2] = 0;

        const QByteArray normalizedName = normalizeDiskFileName(fileName);

        for (int index = 0; index < normalizedName.size() && index < 16; ++index)
            directoryEntry[3 + index] = normalizedName.at(index);

        directoryEntry[19] = static_cast<char>(sideTrack);
        directoryEntry[20] = static_cast<char>(sideSector);
        directoryEntry[21] = static_cast<char>(requestedRecordLength);
        directoryEntry[28] = 1;
        directoryEntry[29] = 0;

        QByteArray sideData(256, '\0');
        sideData[2] = 0;
        sideData[3] = static_cast<char>(requestedRecordLength);
        sideData[4] = static_cast<char>(sideTrack);
        sideData[5] = static_cast<char>(sideSector);

        const int sideOffset = sectorOffset(sideTrack, sideSector);

        if (sideOffset < 0 || sideOffset + 256 > m_imageData.size())
        {
            setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
            return false;
        }

        m_imageData.replace(sideOffset, 256, sideData);
        m_imageData.replace(directoryEntryPosition, 30, directoryEntry);
        m_imageModified = true;

        recordSectorAccess(
            SectorAccessOperation::Write,
            sideTrack,
            sideSector,
            true,
            QString());
    }
    else
    {
        const quint8 existingLength =
            static_cast<quint8>(directoryEntry.at(21));

        // Record-Länge 0 bedeutet: vorhandene REL-Datei mit
        // der im Directory gespeicherten Länge öffnen.
        if (requestedRecordLength != 0 &&
            existingLength != requestedRecordLength)
        {
            setDosStatus(70, QByteArrayLiteral("NO CHANNEL"));
            return false;
        }
    }

    result.recordLength = static_cast<quint8>(directoryEntry.at(21));
    result.firstSideSectorTrack = static_cast<quint8>(directoryEntry.at(19));
    result.firstSideSector = static_cast<quint8>(directoryEntry.at(20));
    result.firstDataTrack = static_cast<quint8>(directoryEntry.at(1));
    result.firstDataSector = static_cast<quint8>(directoryEntry.at(2));

    setDosStatus(0, QByteArrayLiteral("OK"));
    return true;
}

bool IECFoundryDisk::readRelativeRecord(
    const QByteArray& fileName,
    const quint16 recordNumber,
    QByteArray& record)
{
    record.clear();

    int directoryEntryPosition = -1;
    QByteArray directoryEntry;

    if (!findRelativeFileEntry(fileName, directoryEntryPosition, directoryEntry))
    {
        setDosStatus(62, QByteArrayLiteral("FILE NOT FOUND"));
        return false;
    }

    const quint8 recordLength =
        static_cast<quint8>(directoryEntry.at(21));

    if (recordNumber == 0 || recordLength == 0)
    {
        setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return false;
    }

    QList<QPair<quint8, quint8>> sideSectors;
    QList<QPair<quint8, quint8>> dataSectors;

    if (!loadRelativeFileLayout(directoryEntry, sideSectors, dataSectors))
    {
        setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"));
        return false;
    }

    const quint32 startOffset =
        (static_cast<quint32>(recordNumber) - 1U) * recordLength;

    const quint32 endOffset = startOffset + recordLength;

    if (endOffset > static_cast<quint32>(dataSectors.size()) * 254U)
    {
        setDosStatus(50, QByteArrayLiteral("RECORD NOT PRESENT"));
        return false;
    }

    record.reserve(recordLength);

    for (quint32 position = startOffset; position < endOffset; ++position)
    {
        const quint32 sectorIndex = position / 254U;
        const quint32 byteIndex = position % 254U;

        if (sectorIndex >= static_cast<quint32>(dataSectors.size()))
        {
            setDosStatus(50, QByteArrayLiteral("RECORD NOT PRESENT"));
            record.clear();
            return false;
        }

        const QPair<quint8, quint8>& dataSector =
            dataSectors.at(static_cast<int>(sectorIndex));

        QByteArray sectorData;

        if (!readSectorInternal(dataSector.first, dataSector.second, sectorData, false))
        {
            record.clear();
            return false;
        }

        record.append(sectorData.at(static_cast<int>(byteIndex) + 2));
    }

    if (!record.isEmpty() && static_cast<quint8>(record.at(0)) == 0xFF)
    {
        setDosStatus(50, QByteArrayLiteral("RECORD NOT PRESENT"));
        record.clear();
        return false;
    }

    setDosStatus(0, QByteArrayLiteral("OK"));
    return true;
}

bool IECFoundryDisk::writeRelativeRecord(
    const QByteArray& fileName,
    const quint16 recordNumber,
    const QByteArray& record)
{
    int directoryEntryPosition = -1;
    QByteArray directoryEntry;

    if (!findRelativeFileEntry(fileName, directoryEntryPosition, directoryEntry))
    {
        setDosStatus(62, QByteArrayLiteral("FILE NOT FOUND"));
        return false;
    }

    const quint8 recordLength =
        static_cast<quint8>(directoryEntry.at(21));

    if (recordNumber == 0 || recordLength == 0 ||
        record.size() != recordLength)
    {
        setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return false;
    }

    const quint32 startOffset =
        (static_cast<quint32>(recordNumber) - 1U) * recordLength;

    const quint32 endOffset = startOffset + recordLength;

    const quint32 requiredSectorCount = (endOffset + 253U) / 254U;

    if (requiredSectorCount > 720)
    {
        setDosStatus(72, QByteArrayLiteral("DISK FULL"));
        return false;
    }

    QList<QPair<quint8, quint8>> sideSectors;
    QList<QPair<quint8, quint8>> dataSectors;

    if (!loadRelativeFileLayout(directoryEntry, sideSectors, dataSectors))
    {
        setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"));
        return false;
    }

    if (!ensureRelativeDataSectors(
            directoryEntryPosition,
            directoryEntry,
            static_cast<quint16>(requiredSectorCount),
            sideSectors,
            dataSectors))
    {
        return false;
    }

    for (int index = 0; index < record.size(); ++index)
    {
        const quint32 position = startOffset + static_cast<quint32>(index);
        const quint32 sectorIndex = position / 254U;
        const quint32 byteIndex = position % 254U;

        const QPair<quint8, quint8>& dataSector =
            dataSectors.at(static_cast<int>(sectorIndex));

        const int offset = sectorOffset(dataSector.first, dataSector.second);

        if (offset < 0 || offset + 256 > m_imageData.size())
        {
            setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"));
            return false;
        }

        m_imageData[offset + static_cast<int>(byteIndex) + 2] = record.at(index);
        m_imageModified = true;
    }

    setDosStatus(0, QByteArrayLiteral("OK"));
    return true;
}

bool IECFoundryDisk::validateDisk()
{
    return validateDiskInternal();
}

bool IECFoundryDisk::validateDiskInternal()
{
    m_lastError.clear();

    if (!imageValid())
    {
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));
        return false;
    }

    const int bamOffset = sectorOffset(18, 0);

    if (bamOffset < 0 || bamOffset + 256 > m_imageData.size())
    {
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"), 18, 0);
        return false;
    }

    QByteArray bam = m_imageData.mid(bamOffset, 256);

    // Alle Daten-Tracks zunächst vollständig freigeben.
    for (int track = 1; track <= 35; ++track)
    {
        const int bamTrackOffset = 4 + ((track - 1) * 4);

        if (track == 18)
        {
            // Track 18:
            // Sektor 0 = BAM
            // Sektor 1 = erstes Directory
            // Sektoren 2 bis 18 = weitere Directory-Sektoren
            bam[bamTrackOffset] = static_cast<char>(17);
            bam[bamTrackOffset + 1] = static_cast<char>(0xFC);
            bam[bamTrackOffset + 2] = static_cast<char>(0xFF);
            bam[bamTrackOffset + 3] = static_cast<char>(0x07);
            continue;
        }

        const int sectorCount = sectorsOnTrack(track);

        bam[bamTrackOffset] = static_cast<char>(sectorCount);

        for (int bitmapIndex = 0; bitmapIndex < 3; ++bitmapIndex)
        {
            bam[bamTrackOffset + 1 + bitmapIndex] =
                static_cast<char>(0xFF);
        }

        for (int sector = sectorCount; sector < 24; ++sector)
        {
            const int bitmapByte =
                bamTrackOffset + 1 + (sector / 8);

            const quint8 mask =
                static_cast<quint8>(1U << (sector % 8));

            bam[bitmapByte] = static_cast<char>(
                static_cast<quint8>(bam.at(bitmapByte)) &
                static_cast<quint8>(~mask));
        }
    }

    quint8 directoryTrack = 18;
    quint8 directorySector = 1;

    QSet<quint16> visitedDirectorySectors;

    while (directoryTrack != 0)
    {
        if (directoryTrack != 18 ||
            directorySector == 0 ||
            directorySector >= sectorsOnTrack(directoryTrack))
        {
            setDosStatus(
                71,
                QByteArrayLiteral("DIRECTORY ERROR"),
                directoryTrack,
                directorySector);
            return false;
        }

        const quint16 directoryKey =
            (static_cast<quint16>(directoryTrack) << 8) |
            directorySector;

        if (visitedDirectorySectors.contains(directoryKey))
        {
            setDosStatus(
                71,
                QByteArrayLiteral("DIRECTORY ERROR"),
                directoryTrack,
                directorySector);
            return false;
        }

        visitedDirectorySectors.insert(directoryKey);

        // Auch die verwendeten Directory-Sektoren müssen in der
        // BAM als belegt markiert sein.
        if (!markSectorAllocatedInBam(
                bam,
                directoryTrack,
                directorySector))
        {
            setDosStatus(
                66,
                QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                directoryTrack,
                directorySector);
            return false;
        }

        const int directoryOffset =
            sectorOffset(directoryTrack, directorySector);

        if (directoryOffset < 0 ||
            directoryOffset + 256 > m_imageData.size())
        {
            setDosStatus(
                71,
                QByteArrayLiteral("DIRECTORY ERROR"),
                directoryTrack,
                directorySector);
            return false;
        }

        const QByteArray directorySectorData =
            m_imageData.mid(directoryOffset, 256);

        for (int entryOffset = 2;
             entryOffset + 29 < 256;
             entryOffset += 32)
        {
            const quint8 fileType =
                static_cast<quint8>(directorySectorData.at(entryOffset));

            if (fileType == 0)
                continue;

            // Nicht geschlossene Dateien werden beim VALIDATE
            // aus dem Directory entfernt.
            if ((fileType & 0x80U) == 0)
            {
                m_imageData[directoryOffset + entryOffset] = 0;
                m_imageModified = true;
                continue;
            }

            const quint8 fileTypeId = fileType & 0x07U;

            const QByteArray directoryEntry =
                directorySectorData.mid(entryOffset, 30);

            if (fileTypeId == 4)
            {
                QList<QPair<quint8, quint8>> sideSectors;
                QList<QPair<quint8, quint8>> dataSectors;

                if (!loadRelativeFileLayout(
                        directoryEntry,
                        sideSectors,
                        dataSectors))
                {
                    setDosStatus(
                        66,
                        QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                        directoryTrack,
                        directorySector);
                    return false;
                }

                for (const QPair<quint8, quint8>& position : sideSectors)
                {
                    if (position.first == 18)
                        continue;

                    if (!markSectorAllocatedInBam(
                            bam,
                            position.first,
                            position.second))
                    {
                        setDosStatus(
                            66,
                            QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                            position.first,
                            position.second);
                        return false;
                    }
                }

                for (const QPair<quint8, quint8>& position : dataSectors)
                {
                    if (position.first == 18)
                        continue;

                    if (!markSectorAllocatedInBam(
                            bam,
                            position.first,
                            position.second))
                    {
                        setDosStatus(
                            66,
                            QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                            position.first,
                            position.second);
                        return false;
                    }
                }

                continue;
            }

            // PRG, SEQ und USR besitzen eine normale Sektorkette.
            if (fileTypeId != 1 &&
                fileTypeId != 2 &&
                fileTypeId != 3)
            {
                continue;
            }

            quint8 fileTrack =
                static_cast<quint8>(directoryEntry.at(1));

            quint8 fileSector =
                static_cast<quint8>(directoryEntry.at(2));

            QSet<quint16> visitedFileSectors;

            while (fileTrack != 0)
            {
                if (fileTrack == 18 ||
                    fileTrack > 35 ||
                    fileSector >= sectorsOnTrack(fileTrack))
                {
                    setDosStatus(
                        66,
                        QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                        fileTrack,
                        fileSector);
                    return false;
                }

                const quint16 fileKey =
                    (static_cast<quint16>(fileTrack) << 8) |
                    fileSector;

                if (visitedFileSectors.contains(fileKey))
                {
                    setDosStatus(
                        66,
                        QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                        fileTrack,
                        fileSector);
                    return false;
                }

                visitedFileSectors.insert(fileKey);

                if (!markSectorAllocatedInBam(
                        bam,
                        fileTrack,
                        fileSector))
                {
                    setDosStatus(
                        66,
                        QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                        fileTrack,
                        fileSector);
                    return false;
                }

                const int fileOffset =
                    sectorOffset(fileTrack, fileSector);

                if (fileOffset < 0 ||
                    fileOffset + 256 > m_imageData.size())
                {
                    setDosStatus(
                        66,
                        QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                        fileTrack,
                        fileSector);
                    return false;
                }

                const QByteArray fileSectorData =
                    m_imageData.mid(fileOffset, 256);

                fileTrack =
                    static_cast<quint8>(fileSectorData.at(0));

                fileSector =
                    static_cast<quint8>(fileSectorData.at(1));
            }
        }

        directoryTrack =
            static_cast<quint8>(directorySectorData.at(0));

        directorySector =
            static_cast<quint8>(directorySectorData.at(1));
    }

    // BAM-Sektor erst nach erfolgreichem vollständigem Durchlauf
    // ersetzen. So bleibt die bisherige BAM bei einem Fehler erhalten.
    m_imageData.replace(bamOffset, 256, bam);
    m_imageModified = true;

    setDosStatus(0, QByteArrayLiteral("OK"));

    return true;
}

bool IECFoundryDisk::allocateDiskSector(
    const quint8 track,
    const quint8 sector)
{
    m_lastError.clear();

    if (!imageValid())
    {
        m_lastError = QStringLiteral("Es ist kein Disketten-Image geladen.");
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));
        return false;
    }

    if (track < 1 || track > 35 ||
        sector >= sectorsOnTrack(track) ||
        track == 18)
    {
        setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                     track, sector);
        return false;
    }

    const int bamOffset = sectorOffset(18, 0);

    if (bamOffset < 0 || bamOffset + 256 > m_imageData.size())
    {
        m_lastError = QStringLiteral("Der BAM-Sektor ist ungültig.");
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"), 18, 0);
        recordSectorAccess(SectorAccessOperation::Read, 18, 0, false, m_lastError);
        return false;
    }

    QByteArray bam = m_imageData.mid(bamOffset, 256);

    recordSectorAccess(SectorAccessOperation::Read, 18, 0, true, QString());

    const int bamTrackOffset = 4 + ((track - 1) * 4);
    const int bitmapByte = bamTrackOffset + 1 + (sector / 8);

    const quint8 mask =
        static_cast<quint8>(1U << (sector % 8));

    const quint8 bitmap =
        static_cast<quint8>(bam.at(bitmapByte));

    if ((bitmap & mask) == 0)
    {
        // Der angeforderte Sektor ist bereits belegt.
        // Den nächsten freien Sektor ermitteln, aber noch nicht reservieren.
        for (int currentTrack = track; currentTrack <= 35; ++currentTrack)
        {
            if (currentTrack == 18)
                continue;

            const int firstSector =
                currentTrack == track ? sector + 1 : 0;

            const int currentBamOffset =
                4 + ((currentTrack - 1) * 4);

            for (int currentSector = firstSector;
                 currentSector < sectorsOnTrack(currentTrack);
                 ++currentSector)
            {
                const int currentBitmapByte =
                    currentBamOffset + 1 + (currentSector / 8);

                const quint8 currentBitmap =
                    static_cast<quint8>(bam.at(currentBitmapByte));

                const quint8 currentMask =
                    static_cast<quint8>(1U << (currentSector % 8));

                if ((currentBitmap & currentMask) != 0)
                {
                    setDosStatus(
                        65,
                        QByteArrayLiteral("NO BLOCK"),
                        static_cast<quint8>(currentTrack),
                        static_cast<quint8>(currentSector));

                    return false;
                }
            }
        }

        setDosStatus(65, QByteArrayLiteral("NO BLOCK"), 0, 0);
        return false;
    }

    const quint8 freeCount =
        static_cast<quint8>(bam.at(bamTrackOffset));

    if (freeCount == 0)
    {
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"),
                     track, sector);
        return false;
    }

    bam[bitmapByte] = static_cast<char>(
        bitmap & static_cast<quint8>(~mask));

    bam[bamTrackOffset] = static_cast<char>(freeCount - 1);

    m_imageData.replace(bamOffset, 256, bam);
    m_imageModified = true;

    recordSectorAccess(SectorAccessOperation::Write, 18, 0, true, QString());

    setDosStatus(0, QByteArrayLiteral("OK"));
    return true;
}


bool IECFoundryDisk::scratchFiles(
    const QList<QByteArray>& fileNamePatterns)
{
    m_lastError.clear();

    if (!imageValid())
    {
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));
        return false;
    }

    if (fileNamePatterns.isEmpty())
    {
        setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return false;
    }

    QList<QByteArray> normalizedPatterns;

    for (const QByteArray& fileNamePattern : fileNamePatterns)
    {
        const QByteArray normalizedPattern =
            normalizeDiskFileName(fileNamePattern);

        if (normalizedPattern.isEmpty())
        {
            setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
            return false;
        }

        normalizedPatterns.append(normalizedPattern);
    }

    struct ScratchDirectoryEntry
    {
        int position = -1;
    };

    QList<ScratchDirectoryEntry> entriesToScratch;
    QList<QPair<quint8, quint8>> sectorsToRelease;
    QSet<quint16> visitedDirectorySectors;
    QSet<quint16> visitedFileSectors;

    quint8 directoryTrack = 18;
    quint8 directorySector = 1;

    while (directoryTrack != 0)
    {
        if (directoryTrack != 18 ||
            directorySector >= sectorsOnTrack(directoryTrack))
        {
            setDosStatus(
                71,
                QByteArrayLiteral("DIRECTORY ERROR"),
                directoryTrack,
                directorySector);
            return false;
        }

        const quint16 directoryKey =
            (static_cast<quint16>(directoryTrack) << 8) |
            directorySector;

        if (visitedDirectorySectors.contains(directoryKey))
        {
            setDosStatus(
                71,
                QByteArrayLiteral("DIRECTORY ERROR"),
                directoryTrack,
                directorySector);
            return false;
        }

        visitedDirectorySectors.insert(directoryKey);

        const int directoryOffset =
            sectorOffset(directoryTrack, directorySector);

        if (directoryOffset < 0 ||
            directoryOffset + 256 > m_imageData.size())
        {
            setDosStatus(
                71,
                QByteArrayLiteral("DIRECTORY ERROR"),
                directoryTrack,
                directorySector);
            return false;
        }

        const QByteArray directoryData =
            m_imageData.mid(directoryOffset, 256);

        for (int entryOffset = 2;
             entryOffset + 29 < 256;
             entryOffset += 32)
        {
            const quint8 fileType =
                static_cast<quint8>(directoryData.at(entryOffset));

            if (fileType == 0)
                continue;

            const QByteArray existingName =
                normalizeDiskFileName(
                    directoryData.mid(entryOffset + 3, 16));

            bool matches = false;

            for (const QByteArray& pattern : normalizedPatterns)
            {
                if (matchesFileName(pattern, existingName))
                {
                    matches = true;
                    break;
                }
            }

            if (!matches)
                continue;

            const quint8 fileTypeId = fileType & 0x07U;

            const QByteArray directoryEntry =
                directoryData.mid(entryOffset, 30);

            QList<QPair<quint8, quint8>> fileSectors;

            if (fileTypeId == 4)
            {
                QList<QPair<quint8, quint8>> sideSectors;
                QList<QPair<quint8, quint8>> dataSectors;

                if (!loadRelativeFileLayout(
                        directoryEntry,
                        sideSectors,
                        dataSectors))
                {
                    setDosStatus(
                        66,
                        QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                        directoryTrack,
                        directorySector);
                    return false;
                }

                fileSectors.append(sideSectors);
                fileSectors.append(dataSectors);
            }
            else if (fileTypeId == 1 ||
                     fileTypeId == 2 ||
                     fileTypeId == 3)
            {
                quint8 fileTrack =
                    static_cast<quint8>(directoryEntry.at(1));

                quint8 fileSector =
                    static_cast<quint8>(directoryEntry.at(2));

                QSet<quint16> visitedSectorsInFile;

                while (fileTrack != 0)
                {
                    if (fileTrack > 35 ||
                        fileTrack == 18 ||
                        fileSector >= sectorsOnTrack(fileTrack))
                    {
                        setDosStatus(
                            66,
                            QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                            fileTrack,
                            fileSector);
                        return false;
                    }

                    const quint16 fileKey =
                        (static_cast<quint16>(fileTrack) << 8) |
                        fileSector;

                    if (visitedSectorsInFile.contains(fileKey))
                    {
                        setDosStatus(
                            66,
                            QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                            fileTrack,
                            fileSector);
                        return false;
                    }

                    visitedSectorsInFile.insert(fileKey);

                    const int fileOffset =
                        sectorOffset(fileTrack, fileSector);

                    if (fileOffset < 0 ||
                        fileOffset + 256 > m_imageData.size())
                    {
                        setDosStatus(
                            66,
                            QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                            fileTrack,
                            fileSector);
                        return false;
                    }

                    fileSectors.append(qMakePair(fileTrack, fileSector));

                    const QByteArray fileSectorData =
                        m_imageData.mid(fileOffset, 256);

                    fileTrack =
                        static_cast<quint8>(fileSectorData.at(0));

                    fileSector =
                        static_cast<quint8>(fileSectorData.at(1));
                }
            }
            else
            {
                setDosStatus(
                    66,
                    QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                    directoryTrack,
                    directorySector);
                return false;
            }

            for (const QPair<quint8, quint8>& position : fileSectors)
            {
                const quint8 track = position.first;
                const quint8 sector = position.second;

                if (track < 1 ||
                    track > 35 ||
                    track == 18 ||
                    sector >= sectorsOnTrack(track))
                {
                    setDosStatus(
                        66,
                        QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                        track,
                        sector);
                    return false;
                }

                const quint16 sectorKey =
                    (static_cast<quint16>(track) << 8) | sector;

                if (visitedFileSectors.contains(sectorKey))
                {
                    setDosStatus(
                        66,
                        QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                        track,
                        sector);
                    return false;
                }

                visitedFileSectors.insert(sectorKey);
                sectorsToRelease.append(position);
            }

            ScratchDirectoryEntry scratchEntry;
            scratchEntry.position = directoryOffset + entryOffset;
            entriesToScratch.append(scratchEntry);
        }

        directoryTrack =
            static_cast<quint8>(directoryData.at(0));

        directorySector =
            static_cast<quint8>(directoryData.at(1));
    }

    if (!releaseDiskSectors(sectorsToRelease))
    {
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
        return false;
    }

    for (const ScratchDirectoryEntry& entry : entriesToScratch)
    {
        if (entry.position < 0 ||
            entry.position >= m_imageData.size())
        {
            setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
            return false;
        }

        // Nur den Dateityp löschen.
        // Name und Sektoradressen bleiben für eine mögliche
        // spätere Wiederherstellung erhalten.
        m_imageData[entry.position] = 0;
        m_imageModified = true;
    }

    const quint8 scratchedCount =
        static_cast<quint8>(entriesToScratch.size());

    setDosStatus(
        1,
        QByteArrayLiteral("FILES SCRATCHED"),
        scratchedCount,
        0);

    return true;
}

bool IECFoundryDisk::renameFile(
    const QByteArray& newFileName,
    const QByteArray& oldFileName)
{
    m_lastError.clear();

    if (!imageValid())
    {
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));
        return false;
    }

    const QByteArray normalizedNewName =
        normalizeDiskFileName(newFileName);

    const QByteArray normalizedOldName =
        normalizeDiskFileName(oldFileName);

    if (normalizedNewName.isEmpty() ||
        normalizedOldName.isEmpty() ||
        normalizedNewName.size() > 16 ||
        normalizedOldName.size() > 16 ||
        normalizedNewName.contains('*') ||
        normalizedNewName.contains('?') ||
        normalizedOldName.contains('*') ||
        normalizedOldName.contains('?'))
    {
        setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return false;
    }

    if (normalizedNewName == normalizedOldName)
    {
        setDosStatus(0, QByteArrayLiteral("OK"));
        return true;
    }

    int oldEntryPosition = -1;
    bool newNameExists = false;

    quint8 directoryTrack = 18;
    quint8 directorySector = 1;

    QSet<quint16> visitedDirectorySectors;

    while (directoryTrack != 0)
    {
        if (directoryTrack != 18 ||
            directorySector >= sectorsOnTrack(directoryTrack))
        {
            setDosStatus(
                71,
                QByteArrayLiteral("DIRECTORY ERROR"),
                directoryTrack,
                directorySector);
            return false;
        }

        const quint16 directoryKey =
            (static_cast<quint16>(directoryTrack) << 8) |
            directorySector;

        if (visitedDirectorySectors.contains(directoryKey))
        {
            setDosStatus(
                71,
                QByteArrayLiteral("DIRECTORY ERROR"),
                directoryTrack,
                directorySector);
            return false;
        }

        visitedDirectorySectors.insert(directoryKey);

        const int directoryOffset =
            sectorOffset(directoryTrack, directorySector);

        if (directoryOffset < 0 ||
            directoryOffset + 256 > m_imageData.size())
        {
            setDosStatus(
                71,
                QByteArrayLiteral("DIRECTORY ERROR"),
                directoryTrack,
                directorySector);
            return false;
        }

        const QByteArray directoryData =
            m_imageData.mid(directoryOffset, 256);

        for (int entryOffset = 2;
             entryOffset + 29 < 256;
             entryOffset += 32)
        {
            const quint8 fileType =
                static_cast<quint8>(directoryData.at(entryOffset));

            if (fileType == 0)
                continue;

            const QByteArray existingName =
                normalizeDiskFileName(
                    directoryData.mid(entryOffset + 3, 16));

            if (existingName == normalizedOldName)
                oldEntryPosition = directoryOffset + entryOffset;

            if (existingName == normalizedNewName)
                newNameExists = true;
        }

        directoryTrack =
            static_cast<quint8>(directoryData.at(0));

        directorySector =
            static_cast<quint8>(directoryData.at(1));
    }

    if (oldEntryPosition < 0)
    {
        setDosStatus(62, QByteArrayLiteral("FILE NOT FOUND"));
        return false;
    }

    if (newNameExists)
    {
        setDosStatus(63, QByteArrayLiteral("FILE EXISTS"));
        return false;
    }

    if (oldEntryPosition + 18 >= m_imageData.size())
    {
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
        return false;
    }

    QByteArray storedName(16, static_cast<char>(0xA0));

    for (int index = 0; index < normalizedNewName.size(); ++index)
        storedName[index] = normalizedNewName.at(index);

    m_imageData.replace(oldEntryPosition + 3, 16, storedName);
    m_imageModified = true;

    setDosStatus(0, QByteArrayLiteral("OK"));

    return true;
}

bool IECFoundryDisk::formatDisk(
    const QByteArray& diskName,
    const QByteArray& diskId)
{
    m_lastError.clear();

    if (!imageValid())
    {
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));
        return false;
    }

    const QByteArray normalizedDiskName =
        normalizeDiskFileName(diskName);

    const QByteArray normalizedDiskId =
        normalizeDiskFileName(diskId);

    constexpr int RequiredImageSize = 174848;

    if (m_imageData.size() < RequiredImageSize ||
        normalizedDiskName.isEmpty() ||
        normalizedDiskName.size() > 16 ||
        normalizedDiskId.isEmpty() ||
        normalizedDiskId.size() > 2 ||
        normalizedDiskName.contains(',') ||
        normalizedDiskId.contains(','))
    {
        setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return false;
    }

    QByteArray bam(256, '\0');
    QByteArray directory(256, '\0');

    // BAM-Kopf und erster Directory-Sektor.
    bam[0] = static_cast<char>(18);
    bam[1] = static_cast<char>(1);
    bam[2] = 'A';
    bam[3] = static_cast<char>(0);

    // Alle Tracks zunächst vollständig freigeben.
    for (int track = 1; track <= 35; ++track)
    {
        const int bamTrackOffset = 4 + ((track - 1) * 4);

        if (track == 18)
        {
            // Track 18 enthält BAM und Directory.
            // Sektor 0 und 1 bleiben reserviert.
            bam[bamTrackOffset] = static_cast<char>(17);
            bam[bamTrackOffset + 1] = static_cast<char>(0xFC);
            bam[bamTrackOffset + 2] = static_cast<char>(0xFF);
            bam[bamTrackOffset + 3] = static_cast<char>(0x07);
            continue;
        }

        const int sectorCount = sectorsOnTrack(track);

        bam[bamTrackOffset] = static_cast<char>(sectorCount);

        for (int bitmapIndex = 0; bitmapIndex < 3; ++bitmapIndex)
            bam[bamTrackOffset + 1 + bitmapIndex] =
                static_cast<char>(0xFF);

        for (int sector = sectorCount; sector < 24; ++sector)
        {
            const int bitmapByte =
                bamTrackOffset + 1 + (sector / 8);

            const quint8 mask =
                static_cast<quint8>(1U << (sector % 8));

            bam[bitmapByte] = static_cast<char>(
                static_cast<quint8>(bam.at(bitmapByte)) &
                static_cast<quint8>(~mask));
        }
    }

    // Diskettenname, ID und DOS-Typ.
    for (int index = 0; index < 16; ++index)
        bam[144 + index] = static_cast<char>(0xA0);

    for (int index = 0; index < normalizedDiskName.size(); ++index)
        bam[144 + index] = normalizedDiskName.at(index);

    bam[160] = static_cast<char>(0xA0);
    bam[161] = static_cast<char>(0xA0);

    bam[162] = normalizedDiskId.at(0);
    bam[163] = normalizedDiskId.size() > 1
                   ? normalizedDiskId.at(1)
                   : static_cast<char>(0xA0);

    bam[164] = static_cast<char>(0xA0);
    bam[165] = '2';
    bam[166] = 'A';
    bam[167] = static_cast<char>(0xA0);

    // Das Directory beginnt auf Track 18, Sektor 1.
    // 0/0xFF kennzeichnet das Ende der Directory-Kette.
    directory[0] = static_cast<char>(0);
    directory[1] = static_cast<char>(0xFF);

    const int bamOffset = sectorOffset(18, 0);
    const int directoryOffset = sectorOffset(18, 1);

    if (bamOffset < 0 ||
        directoryOffset < 0 ||
        bamOffset + 256 > m_imageData.size() ||
        directoryOffset + 256 > m_imageData.size())
    {
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
        return false;
    }

    // Erst nach vollständiger Vorbereitung beide Sektoren ersetzen.
    m_imageData.replace(bamOffset, 256, bam);
    m_imageData.replace(directoryOffset, 256, directory);

    m_imageModified = true;

    setDosStatus(0, QByteArrayLiteral("OK"));

    return true;
}

bool IECFoundryDisk::copyFiles(
    const QByteArray& newFileName,
    const QList<QByteArray>& sourceFileNames)
{
    m_lastError.clear();

    if (!imageValid())
    {
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));
        return false;
    }

    if (sourceFileNames.isEmpty() ||
        sourceFileNames.size() > 4)
    {
        setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return false;
    }

    if (!m_fileWriteStates.isEmpty())
    {
        setDosStatus(60, QByteArrayLiteral("WRITE FILE OPEN"));
        return false;
    }

    const QByteArray normalizedNewName =
        normalizeDiskFileName(newFileName);

    if (normalizedNewName.isEmpty() ||
        normalizedNewName.size() > 16 ||
        normalizedNewName.contains('*') ||
        normalizedNewName.contains('?'))
    {
        setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return false;
    }

    for (int index = 0; index < normalizedNewName.size(); ++index)
    {
        const quint8 character =
            static_cast<quint8>(normalizedNewName.at(index));

        if (character < 0x20 ||
            character == 0x22 ||
            character == 0x2A ||
            character == 0x3F ||
            character == 0x3A)
        {
            setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
            return false;
        }
    }

    if (fileNameExists(normalizedNewName))
    {
        setDosStatus(63, QByteArrayLiteral("FILE EXISTS"));
        return false;
    }

    int directoryEntryPosition = -1;

    if (!findDirectoryEntryPosition(directoryEntryPosition))
        return false;

    QByteArray copiedData;
    quint8 outputFileType = 0;

    QSet<quint16> visitedSourceSectors;

    for (int sourceIndex = 0;
         sourceIndex < sourceFileNames.size();
         ++sourceIndex)
    {
        const QByteArray normalizedSourceName =
            normalizeDiskFileName(sourceFileNames.at(sourceIndex));

        if (normalizedSourceName.isEmpty() ||
            normalizedSourceName.size() > 16 ||
            normalizedSourceName.contains('*') ||
            normalizedSourceName.contains('?') ||
            normalizedSourceName == normalizedNewName)
        {
            setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
            return false;
        }

        for (int index = 0; index < normalizedSourceName.size(); ++index)
        {
            const quint8 character =
                static_cast<quint8>(normalizedSourceName.at(index));

            if (character < 0x20 ||
                character == 0x22 ||
                character == 0x2A ||
                character == 0x3F ||
                character == 0x3A)
            {
                setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
                return false;
            }
        }

        quint8 directoryTrack = 18;
        quint8 directorySector = 1;

        bool fileFound = false;
        quint8 fileType = 0;
        quint8 fileTrack = 0;
        quint8 fileSector = 0;

        QSet<quint16> visitedDirectorySectors;

        while (directoryTrack != 0)
        {
            if (directoryTrack != 18 ||
                directorySector >= sectorsOnTrack(directoryTrack))
            {
                setDosStatus(
                    71,
                    QByteArrayLiteral("DIRECTORY ERROR"),
                    directoryTrack,
                    directorySector);
                return false;
            }

            const quint16 directoryKey =
                (static_cast<quint16>(directoryTrack) << 8) |
                directorySector;

            if (visitedDirectorySectors.contains(directoryKey))
            {
                setDosStatus(
                    71,
                    QByteArrayLiteral("DIRECTORY ERROR"),
                    directoryTrack,
                    directorySector);
                return false;
            }

            visitedDirectorySectors.insert(directoryKey);

            const int directoryOffset =
                sectorOffset(directoryTrack, directorySector);

            if (directoryOffset < 0 ||
                directoryOffset + 256 > m_imageData.size())
            {
                setDosStatus(
                    71,
                    QByteArrayLiteral("DIRECTORY ERROR"),
                    directoryTrack,
                    directorySector);
                return false;
            }

            const QByteArray directoryData =
                m_imageData.mid(directoryOffset, 256);

            for (int entryOffset = 2;
                 entryOffset + 29 < 256;
                 entryOffset += 32)
            {
                const quint8 entryType =
                    static_cast<quint8>(directoryData.at(entryOffset));

                if (entryType == 0)
                    continue;

                const QByteArray entryName =
                    normalizeDiskFileName(
                        directoryData.mid(entryOffset + 3, 16));

                if (entryName != normalizedSourceName)
                    continue;

                fileType = entryType & 0x07U;
                fileTrack =
                    static_cast<quint8>(directoryData.at(entryOffset + 1));
                fileSector =
                    static_cast<quint8>(directoryData.at(entryOffset + 2));

                fileFound = true;
                break;
            }

            if (fileFound)
                break;

            directoryTrack =
                static_cast<quint8>(directoryData.at(0));

            directorySector =
                static_cast<quint8>(directoryData.at(1));
        }

        if (!fileFound)
        {
            setDosStatus(62, QByteArrayLiteral("FILE NOT FOUND"));
            return false;
        }

        // Unterstützt werden SEQ, PRG und USR.
        // REL-Dateien benötigen eine eigene Behandlung.
        if (fileType != 1 && fileType != 2 && fileType != 3)
        {
            setDosStatus(64, QByteArrayLiteral("FILE TYPE MISMATCH"));
            return false;
        }

        // Mehrere Dateien dürfen nur SEQ- oder USR-Dateien sein.
        if (sourceFileNames.size() > 1 &&
            fileType != 1 &&
            fileType != 3)
        {
            setDosStatus(64, QByteArrayLiteral("FILE TYPE MISMATCH"));
            return false;
        }

        if (sourceIndex == 0)
            outputFileType = fileType;

        if (fileTrack == 0)
        {
            if (fileSector != 0 || fileType == 2)
            {
                setDosStatus(
                    66,
                    QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"));
                return false;
            }

            continue;
        }

        QSet<quint16> visitedFileSectors;

        while (fileTrack != 0)
        {
            if (fileTrack > 35 ||
                fileTrack == 18 ||
                fileSector >= sectorsOnTrack(fileTrack))
            {
                setDosStatus(
                    66,
                    QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                    fileTrack,
                    fileSector);
                return false;
            }

            const quint16 sectorKey =
                (static_cast<quint16>(fileTrack) << 8) |
                fileSector;

            if (visitedFileSectors.contains(sectorKey) ||
                visitedSourceSectors.contains(sectorKey))
            {
                setDosStatus(
                    66,
                    QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                    fileTrack,
                    fileSector);
                return false;
            }

            visitedFileSectors.insert(sectorKey);
            visitedSourceSectors.insert(sectorKey);

            QByteArray sectorData;

            if (!readSectorInternal(
                    fileTrack,
                    fileSector,
                    sectorData,
                    true))
            {
                return false;
            }

            const quint8 nextTrack =
                static_cast<quint8>(sectorData.at(0));

            const quint8 nextSector =
                static_cast<quint8>(sectorData.at(1));

            if (nextTrack != 0)
            {
                if (nextTrack == 18 ||
                    sectorOffset(nextTrack, nextSector) < 0)
                {
                    setDosStatus(
                        66,
                        QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                        nextTrack,
                        nextSector);
                    return false;
                }

                copiedData.append(sectorData.mid(2, 254));
            }
            else
            {
                const int payloadSize =
                    static_cast<int>(nextSector) - 1;

                if (payloadSize < 0 || payloadSize > 254)
                {
                    setDosStatus(
                        66,
                        QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                        fileTrack,
                        fileSector);
                    return false;
                }

                copiedData.append(sectorData.mid(2, payloadSize));
            }

            fileTrack = nextTrack;
            fileSector = nextSector;
        }

        if (fileType == 2 && copiedData.size() < 2)
        {
            setDosStatus(23, QByteArrayLiteral("READ ERROR"));
            return false;
        }
    }

    const int requiredSectorCount =
        (copiedData.size() + 253) / 254;

    const int bamOffset = sectorOffset(18, 0);

    if (bamOffset < 0 ||
        bamOffset + 256 > m_imageData.size())
    {
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
        return false;
    }

    QByteArray workingImage = m_imageData;
    QByteArray bam = workingImage.mid(bamOffset, 256);

    QList<QPair<quint8, quint8>> allocatedSectors;

    for (int track = 1;
         track <= 35 && allocatedSectors.size() < requiredSectorCount;
         ++track)
    {
        if (track == 18)
            continue;

        const int trackBamOffset =
            4 + ((track - 1) * 4);

        quint8 freeCount =
            static_cast<quint8>(bam.at(trackBamOffset));

        for (int sector = 0;
             sector < sectorsOnTrack(track) &&
             allocatedSectors.size() < requiredSectorCount;
             ++sector)
        {
            const int bitmapByte =
                trackBamOffset + 1 + (sector / 8);

            const quint8 bitmap =
                static_cast<quint8>(bam.at(bitmapByte));

            const quint8 mask =
                static_cast<quint8>(1U << (sector % 8));

            if ((bitmap & mask) == 0)
                continue;

            bam[bitmapByte] =
                static_cast<char>(bitmap & static_cast<quint8>(~mask));

            if (freeCount > 0)
                --freeCount;

            allocatedSectors.append(
                qMakePair(
                    static_cast<quint8>(track),
                    static_cast<quint8>(sector)));
        }

        bam[trackBamOffset] = static_cast<char>(freeCount);
    }

    if (allocatedSectors.size() != requiredSectorCount)
    {
        setDosStatus(72, QByteArrayLiteral("DISK FULL"));
        return false;
    }

    workingImage.replace(bamOffset, 256, bam);

    int dataPosition = 0;

    for (int index = 0; index < allocatedSectors.size(); ++index)
    {
        const int payloadSize =
            qMin(254, copiedData.size() - dataPosition);

        QByteArray sectorData(256, '\0');

        if (index + 1 < allocatedSectors.size())
        {
            sectorData[0] =
                static_cast<char>(allocatedSectors.at(index + 1).first);

            sectorData[1] =
                static_cast<char>(allocatedSectors.at(index + 1).second);
        }
        else
        {
            sectorData[0] = 0;
            sectorData[1] =
                static_cast<char>(payloadSize + 1);
        }

        if (payloadSize > 0)
        {
            sectorData.replace(
                2,
                payloadSize,
                copiedData.mid(dataPosition, payloadSize));
        }

        const int offset =
            sectorOffset(
                allocatedSectors.at(index).first,
                allocatedSectors.at(index).second);

        if (offset < 0 ||
            offset + 256 > workingImage.size())
        {
            setDosStatus(
                66,
                QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"),
                allocatedSectors.at(index).first,
                allocatedSectors.at(index).second);
            return false;
        }

        workingImage.replace(offset, 256, sectorData);

        dataPosition += payloadSize;
    }

    QByteArray directoryEntry(30, '\0');

    directoryEntry[0] =
        static_cast<char>(0x80U | outputFileType);

    if (!allocatedSectors.isEmpty())
    {
        directoryEntry[1] =
            static_cast<char>(allocatedSectors.first().first);

        directoryEntry[2] =
            static_cast<char>(allocatedSectors.first().second);
    }

    for (int index = 0; index < 16; ++index)
        directoryEntry[3 + index] = static_cast<char>(0xA0);

    for (int index = 0; index < normalizedNewName.size(); ++index)
        directoryEntry[3 + index] = normalizedNewName.at(index);

    const quint16 blockCount =
        static_cast<quint16>(allocatedSectors.size());

    directoryEntry[28] =
        static_cast<char>(blockCount & 0xFF);

    directoryEntry[29] =
        static_cast<char>((blockCount >> 8) & 0xFF);

    if (directoryEntryPosition < 0 ||
        directoryEntryPosition + 30 > workingImage.size())
    {
        setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"));
        return false;
    }

    workingImage.replace(
        directoryEntryPosition,
        30,
        directoryEntry);

    m_imageData = workingImage;
    m_imageModified = true;

    for (const QPair<quint8, quint8>& position : allocatedSectors)
    {
        recordSectorAccess(
            SectorAccessOperation::Write,
            position.first,
            position.second,
            true,
            QString());
    }

    setDosStatus(0, QByteArrayLiteral("OK"));

    return true;
}

bool IECFoundryDisk::markSectorAllocatedInBam(
    QByteArray& bam,
    const quint8 track,
    const quint8 sector) const
{
    if (bam.size() != 256 ||
        track < 1 ||
        track > 35 ||
        sector >= sectorsOnTrack(track))
    {
        return false;
    }

    const int trackBamOffset = 4 + ((track - 1) * 4);
    const int bitmapByte = trackBamOffset + 1 + (sector / 8);

    if (trackBamOffset + 3 >= bam.size() ||
        bitmapByte >= bam.size())
    {
        return false;
    }

    const quint8 mask =
        static_cast<quint8>(1U << (sector % 8));

    const quint8 bitmap =
        static_cast<quint8>(bam.at(bitmapByte));

    // Der Sektor ist bereits als belegt markiert.
    if ((bitmap & mask) == 0)
        return true;

    const quint8 freeCount =
        static_cast<quint8>(bam.at(trackBamOffset));

    if (freeCount == 0)
        return false;

    bam[bitmapByte] =
        static_cast<char>(bitmap & static_cast<quint8>(~mask));

    bam[trackBamOffset] =
        static_cast<char>(freeCount - 1);

    return true;
}


bool IECFoundryDisk::createImage(
    const QString& fileName,
    const QByteArray& diskName,
    const QByteArray& diskId)
{
    m_lastError.clear();

    if (fileName.isEmpty())
    {
        m_lastError = QStringLiteral("Es wurde kein Ausgabepfad für das Disk-Image angegeben.");
        return false;
    }

    if (!m_fileWriteStates.isEmpty())
    {
        m_lastError = QStringLiteral("Es sind noch Dateischreibvorgänge geöffnet.");
        return false;
    }

    const QString previousFileName = m_imageFileName;
    const QByteArray previousImageData = m_imageData;
    const bool previousImageValid = m_imageValid;
    const bool previousImageModified = m_imageModified;

    m_imageFileName = fileName;
    m_imageData = QByteArray(174848, '\0');
    m_imageValid = true;
    m_imageModified = false;

    if (!formatDisk(diskName, diskId))
    {
        const QString formatError = m_lastError.isEmpty()
        ? QStringLiteral("Das Disk-Image konnte nicht formatiert werden.")
        : m_lastError;

        m_imageFileName = previousFileName;
        m_imageData = previousImageData;
        m_imageValid = previousImageValid;
        m_imageModified = previousImageModified;

        m_lastError = formatError;
        return false;
    }

    m_imageModified = true;
    setDosStatus(0, QByteArrayLiteral("OK"));

    return true;
}



bool IECFoundryDisk::addHostFile(const QString& filePath, const bool programFile)
{
    m_lastError.clear();

    if (!imageValid())
    {
        m_lastError = QStringLiteral("Es ist kein Disk-Image zum Hinzufügen einer Datei geladen.");
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));
        return false;
    }

    const QFileInfo fileInfo(filePath);

    if (!fileInfo.exists() || !fileInfo.isFile())
    {
        m_lastError = QStringLiteral("Die Quelldatei existiert nicht oder ist keine reguläre Datei: %1").arg(filePath);
        return false;
    }

    QString hostFileName = fileInfo.fileName();
    bool isProgramFile = programFile;

    const QString suffix = fileInfo.suffix();

    if (suffix.compare(QStringLiteral("prg"), Qt::CaseInsensitive) == 0)
    {
        hostFileName.chop(suffix.size() + 1);
        isProgramFile = true;
    }
    else if (suffix.compare(QStringLiteral("seq"), Qt::CaseInsensitive) == 0)
    {
        hostFileName.chop(suffix.size() + 1);
        isProgramFile = false;
    }

    const QByteArray diskFileName = hostFileName.toLatin1();

    if (diskFileName.isEmpty() || QString::fromLatin1(diskFileName) != hostFileName)
    {
        m_lastError = QStringLiteral("Der Dateiname kann nicht unverändert als C64-Disk-Dateiname übernommen werden: %1").arg(hostFileName);
        return false;
    }

    if (diskFileName.size() > 16)
    {
        m_lastError = QStringLiteral("Der Dateiname ist länger als die auf einer C64-Disk erlaubten 16 Zeichen: %1").arg(hostFileName);
        return false;
    }

    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly))
    {
        m_lastError = QStringLiteral("Die Quelldatei konnte nicht geöffnet werden: %1\n%2").arg(filePath, file.errorString());
        return false;
    }

    const QByteArray data = file.readAll();

    if (file.error() != QFileDevice::NoError)
    {
        m_lastError = QStringLiteral("Fehler beim Lesen der Quelldatei: %1\n%2").arg(filePath, file.errorString());
        return false;
    }

    if (isProgramFile)
    {
        if (data.size() < 2)
        {
            m_lastError = QStringLiteral("Die PRG-Datei ist ungültig oder zu kurz: %1").arg(filePath);
            return false;
        }

        if (!savePrgFile(diskFileName, data))
        {
            m_lastError = QStringLiteral("Die PRG-Datei konnte nicht auf die Disk übernommen werden: %1\n%2").arg(hostFileName, m_lastError);
            return false;
        }

        return true;
    }

    if (!beginFileWrite(0, diskFileName, true))
    {
        m_lastError = QStringLiteral("Die SEQ-Datei konnte nicht angelegt werden: %1").arg(hostFileName);
        return false;
    }

    if (!data.isEmpty() && !appendFileWriteData(0, data))
    {
        const QString writeError = m_lastError;
        cancelFileWrite(0);
        m_lastError = QStringLiteral("Die SEQ-Datei konnte nicht geschrieben werden: %1\n%2").arg(hostFileName, writeError);
        return false;
    }

    if (!finishFileWrite(0))
    {
        m_lastError = QStringLiteral("Die SEQ-Datei konnte nicht abgeschlossen werden: %1").arg(hostFileName);
        return false;
    }

    return true;
}

bool IECFoundryDisk::readFileData(const QByteArray& fileName, const quint8 expectedFileType, QByteArray& data)
{
    m_lastError.clear();
    data.clear();
    setDosStatus(0, QByteArrayLiteral("OK"));

    if (!imageValid())
    {
        m_lastError = QStringLiteral("Kein Disketten-Image geladen.");
        setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));
        return false;
    }

    if (expectedFileType != 1 && expectedFileType != 2)
    {
        m_lastError = QStringLiteral("Der angeforderte Dateityp wird nicht unterstützt.");
        setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return false;
    }

    const QByteArray requestedName = normalizeDiskFileName(fileName);

    if (requestedName.isEmpty())
    {
        m_lastError = QStringLiteral("Es wurde kein Dateiname angegeben.");
        setDosStatus(34, QByteArrayLiteral("NO FILE GIVEN"));
        return false;
    }

    quint8 directoryTrack = 18;
    quint8 directorySector = 1;
    quint8 fileTrack = 0;
    quint8 fileSector = 0;
    quint8 fileType = 0;
    bool fileFound = false;

    QSet<quint16> visitedDirectorySectors;

    while (directoryTrack != 0)
    {
        if (directoryTrack == 18 && directorySector >= 19)
        {
            m_lastError = QStringLiteral("Ungültiger Directory-Sektor.");
            setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"), directoryTrack, directorySector);
            return false;
        }

        const quint16 sectorKey =
            (static_cast<quint16>(directoryTrack) << 8) | directorySector;

        if (visitedDirectorySectors.contains(sectorKey))
        {
            m_lastError = QStringLiteral("Die Directory-Sektorkette enthält einen Zyklus.");
            setDosStatus(71, QByteArrayLiteral("DIRECTORY ERROR"), directoryTrack, directorySector);
            return false;
        }

        visitedDirectorySectors.insert(sectorKey);

        QByteArray directoryData;

        if (!readSectorInternal(directoryTrack, directorySector, directoryData, false))
            return false;

        for (int entryOffset = 2; entryOffset + 29 < directoryData.size(); entryOffset += 32)
        {
            const quint8 entryType = static_cast<quint8>(directoryData.at(entryOffset));

            if ((entryType & 0x07U) != 1 && (entryType & 0x07U) != 2)
                continue;

            const QByteArray entryName =
                normalizeDiskFileName(directoryData.mid(entryOffset + 3, 16));

            if (entryName != requestedName)
                continue;

            fileType = entryType & 0x07U;
            fileTrack = static_cast<quint8>(directoryData.at(entryOffset + 1));
            fileSector = static_cast<quint8>(directoryData.at(entryOffset + 2));
            fileFound = true;
            break;
        }

        if (fileFound)
            break;

        directoryTrack = static_cast<quint8>(directoryData.at(0));
        directorySector = static_cast<quint8>(directoryData.at(1));
    }

    if (!fileFound)
    {
        m_lastError = QStringLiteral("Datei auf der Disk nicht gefunden: %1")
        .arg(QString::fromLatin1(requestedName));
        setDosStatus(62, QByteArrayLiteral("FILE NOT FOUND"));
        return false;
    }

    if (fileType != expectedFileType)
    {
        m_lastError = QStringLiteral("Der Dateityp auf der Disk stimmt nicht mit der angeforderten Host-Dateiendung überein.");
        setDosStatus(64, QByteArrayLiteral("FILE TYPE MISMATCH"));
        return false;
    }

    if (fileTrack == 0)
    {
        if (fileSector != 0 || fileType == 2)
        {
            m_lastError = QStringLiteral("Der Directory-Eintrag einer leeren Datei ist ungültig.");
            setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"));
            return false;
        }

        return true;
    }

    if (fileTrack == 18 || sectorOffset(fileTrack, fileSector) < 0)
    {
        m_lastError = QStringLiteral("Der erste Dateisektor ist ungültig.");
        setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"), fileTrack, fileSector);
        return false;
    }

    QByteArray fileData;
    QSet<quint16> visitedFileSectors;

    while (fileTrack != 0)
    {
        if (fileTrack == 18 || sectorOffset(fileTrack, fileSector) < 0)
        {
            m_lastError = QStringLiteral("Die Dateisektorkette enthält einen ungültigen Sektor.");
            setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"), fileTrack, fileSector);
            return false;
        }

        const quint16 sectorKey =
            (static_cast<quint16>(fileTrack) << 8) | fileSector;

        if (visitedFileSectors.contains(sectorKey))
        {
            m_lastError = QStringLiteral("Die Dateisektorkette enthält einen Zyklus.");
            setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"), fileTrack, fileSector);
            return false;
        }

        visitedFileSectors.insert(sectorKey);

        QByteArray sectorData;

        if (!readSectorInternal(fileTrack, fileSector, sectorData, false))
            return false;

        const quint8 nextTrack = static_cast<quint8>(sectorData.at(0));
        const quint8 nextSector = static_cast<quint8>(sectorData.at(1));

        if (nextTrack != 0)
        {
            if (nextTrack == 18 || sectorOffset(nextTrack, nextSector) < 0)
            {
                m_lastError = QStringLiteral("Die Dateisektorkette enthält einen ungültigen Folge-Sektor.");
                setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"), nextTrack, nextSector);
                return false;
            }

            fileData.append(sectorData.mid(2, 254));
        }
        else
        {
            const int payloadSize = static_cast<int>(nextSector) - 1;

            if (payloadSize < 0 || payloadSize > 254)
            {
                m_lastError = QStringLiteral("Der letzte Dateisektor enthält eine ungültige Länge.");
                setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"), fileTrack, fileSector);
                return false;
            }

            fileData.append(sectorData.mid(2, payloadSize));
        }

        fileTrack = nextTrack;
        fileSector = nextSector;
    }

    if (fileType == 2 && fileData.size() < 2)
    {
        m_lastError = QStringLiteral("Die PRG-Datei enthält keine vollständige Ladeadresse.");
        setDosStatus(23, QByteArrayLiteral("READ ERROR"));
        return false;
    }

    data = fileData;

    return true;
}
