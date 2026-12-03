#include "IECFoundryDrive.h"

#include "IECFoundryDisk.h"

#include <QSharedPointer>
#include <QQueue>
#include <QDebug>


IECFoundryDrive::IECFoundryDrive(const DeviceId id)
    : IECDevice(id)
{
    m_configuration.setId(id);
}


IECFoundryDrive::~IECFoundryDrive()
{
    for (IECFoundryDisk* ptrDisk : m_disks)
        delete ptrDisk;

    m_disks.clear();
}


bool IECFoundryDrive::setConfiguration(const IECFoundryDriveConfiguration& configuration)
{
    if (configuration.slotCount() > IECFoundryDriveConfiguration::MaximumDiskCount)
        return false;

    if (configuration.startDeviceNumber() < 4 || configuration.endDeviceNumber() > 30)
        return false;

    const bool rebuild = configuration.startDeviceNumber() != m_configuration.startDeviceNumber() ||
                         configuration.slotCount() != m_configuration.slotCount();

    IECFoundryDriveConfiguration newConfiguration = configuration;
    newConfiguration.setId(id());

    if (rebuild)
    {
        for (IECFoundryDisk* ptrDisk : m_disks)
            delete ptrDisk;

        m_disks.clear();
        m_channelStates.clear();

        m_configuration = newConfiguration;

        for (int slotIndex = 0; slotIndex < m_configuration.slotCount(); ++slotIndex)
        {
            IECFoundryDiskConfiguration* ptrDiskConfiguration = m_configuration.diskConfiguration(slotIndex);

            if (ptrDiskConfiguration == nullptr)
                continue;

            ptrDiskConfiguration->setDiskId(m_nextDiskId++);
            ptrDiskConfiguration->setSlotIndex(slotIndex);
            ptrDiskConfiguration->setDeviceNumber(static_cast<quint8>(m_configuration.startDeviceNumber() + slotIndex));

            m_disks.append(new IECFoundryDisk(*ptrDiskConfiguration));

            DiskChannelState channelState;
            channelState.channels.resize(16);
            m_channelStates.append(channelState);
        }

        return true;
    }

    bool success = true;

    for (int slotIndex = 0; slotIndex < m_disks.size(); ++slotIndex)
    {
        IECFoundryDiskConfiguration* ptrDiskConfiguration = newConfiguration.diskConfiguration(slotIndex);

        if (ptrDiskConfiguration == nullptr)
            continue;

        IECFoundryDisk* ptrDisk = m_disks.at(slotIndex);

        ptrDiskConfiguration->setDiskId(ptrDisk->diskId());
        ptrDiskConfiguration->setSlotIndex(slotIndex);
        ptrDiskConfiguration->setDeviceNumber(static_cast<quint8>(newConfiguration.startDeviceNumber() + slotIndex));

        if (!ptrDisk->setConfiguration(*ptrDiskConfiguration))
            success = false;
    }

    m_configuration = newConfiguration;

    return success;
}


IECFoundryDriveConfiguration IECFoundryDrive::configuration() const
{
    IECFoundryDriveConfiguration result = m_configuration;
    result.setId(id());

    return result;
}


int IECFoundryDrive::diskCount() const
{
    return m_disks.size();
}


IECFoundryDisk* IECFoundryDrive::disk(const int slotIndex) const
{
    if (slotIndex < 0 || slotIndex >= m_disks.size())
        return nullptr;

    return m_disks.at(slotIndex);
}


IECFoundryDisk* IECFoundryDrive::diskByDeviceNumber(const quint8 deviceNumber) const
{
    return findDisk(deviceNumber);
}


IECFoundryDisk* IECFoundryDrive::findDisk(const quint8 deviceNumber) const
{
    const int slotIndex = static_cast<int>(deviceNumber) - m_configuration.startDeviceNumber();

    if (slotIndex < 0 || slotIndex >= m_disks.size())
        return nullptr;

    return m_disks.at(slotIndex);
}


IECFoundryDrive::ChannelState* IECFoundryDrive::findChannelState(
    const quint8 deviceNumber, const quint8 channel)
{
    if (channel > 15)
        return nullptr;

    const int slotIndex = static_cast<int>(deviceNumber) - m_configuration.startDeviceNumber();

    if (slotIndex < 0 || slotIndex >= m_channelStates.size())
        return nullptr;

    DiskChannelState& diskState = m_channelStates[slotIndex];

    if (channel >= diskState.channels.size())
        return nullptr;

    return &diskState.channels[channel];
}


bool IECFoundryDrive::setDiskEnabled(
    const quint8 deviceNumber, const bool enabled)
{
    IECFoundryDisk* ptrDisk = findDisk(deviceNumber);

    if (ptrDisk == nullptr)
        return false;

    IECFoundryDiskConfiguration* ptrConfiguration =
        m_configuration.diskConfiguration(ptrDisk->slotIndex());

    if (ptrConfiguration == nullptr)
        return false;

    ptrDisk->setEnabled(enabled);
    ptrConfiguration->setEnabled(enabled);

    return true;
}


bool IECFoundryDrive::insertImage(const quint8 deviceNumber, const QString& fileName)
{
    IECFoundryDisk* ptrDisk = findDisk(deviceNumber);

    if (ptrDisk == nullptr)
        return false;

    DiskChannelState& diskState = m_channelStates[ptrDisk->slotIndex()];

    for (int channel = 0; channel < diskState.channels.size(); ++channel)
    {
        ChannelState& channelState = diskState.channels[channel];

        if (channelState.writingFile)
            ptrDisk->cancelFileWrite(static_cast<quint8>(channel));

        channelState = ChannelState();
    }

    if (!ptrDisk->insertImage(fileName))
        return false;

    IECFoundryDiskConfiguration* ptrConfiguration =
        m_configuration.diskConfiguration(ptrDisk->slotIndex());

    if (ptrConfiguration == nullptr)
        return false;

    ptrConfiguration->setImageFileName(ptrDisk->imageFileName());

    return true;
}


bool IECFoundryDrive::ejectImage(const quint8 deviceNumber)
{
    IECFoundryDisk* ptrDisk = findDisk(deviceNumber);

    if (ptrDisk == nullptr)
        return false;

    DiskChannelState& diskState = m_channelStates[ptrDisk->slotIndex()];

    for (int channel = 0; channel < diskState.channels.size(); ++channel)
    {
        ChannelState& channelState = diskState.channels[channel];

        if (channelState.writingFile)
            ptrDisk->cancelFileWrite(static_cast<quint8>(channel));

        channelState = ChannelState();
    }

    if (!ptrDisk->ejectImage())
        return false;

    IECFoundryDiskConfiguration* ptrConfiguration =
        m_configuration.diskConfiguration(ptrDisk->slotIndex());

    if (ptrConfiguration == nullptr)
        return false;

    ptrConfiguration->setImageFileName(QString());

    return true;
}

bool IECFoundryDrive::saveImage(const quint8 deviceNumber)
{
    IECFoundryDisk* ptrDisk = findDisk(deviceNumber);

    return ptrDisk != nullptr && ptrDisk->saveImage();
}


void IECFoundryDrive::reset()
{
    m_events.clear();

    for (int slotIndex = 0; slotIndex < m_channelStates.size(); ++slotIndex)
    {
        IECFoundryDisk* ptrDisk = m_disks.value(slotIndex);
        DiskChannelState& diskState = m_channelStates[slotIndex];

        for (int channel = 0; channel < diskState.channels.size(); ++channel)
        {
            ChannelState& channelState = diskState.channels[channel];

            if (ptrDisk != nullptr && channelState.writingFile)
                ptrDisk->cancelFileWrite(static_cast<quint8>(channel));

            channelState = ChannelState();
        }
    }

    for (IECFoundryDisk* ptrDisk : m_disks)
    {
        ptrDisk->takeSectorAccessEvents();
        ptrDisk->takeImageEvents();
    }
}




void IECFoundryDrive::processEvent(
    const IECProtocolEvent& event,
    IECProtocolResponse& response)
{
    response.type = IECProtocolResponse::Type::None;
    response.data.clear();
    response.lastBlock = true;

    IECFoundryDisk* ptrDisk = findDisk(event.deviceNumber);

    if (ptrDisk == nullptr || !ptrDisk->enabled())
        return;

    ChannelState* ptrChannelState =
        findChannelState(event.deviceNumber, event.secondaryAddress);

    if (ptrChannelState == nullptr)
        return;

    switch (event.type)
    {
    case IECProtocolEvent::Type::DeviceSelected:
        break;

    case IECProtocolEvent::Type::Open:
        if (ptrChannelState->writingFile)
            ptrDisk->cancelFileWrite(event.secondaryAddress);

        *ptrChannelState = ChannelState();
        ptrChannelState->opened = true;
        ptrChannelState->type = event.secondaryAddress == 15
                                    ? ChannelType::DosCommand
                                    : ChannelType::File;
        if (event.secondaryAddress == 15)
        {
            qDebug().noquote()
            << "DOS CHANNEL OPEN:"
            << "Device=" << event.deviceNumber
            << "SA=" << event.secondaryAddress;
        }
        break;

    case IECProtocolEvent::Type::Close:
        if (ptrChannelState->writingFile)
        {
            if (ptrChannelState->sequentialWrite)
            {
                const bool success =
                    ptrDisk->finishFileWrite(event.secondaryAddress);

                qDebug().noquote()
                    << "DRIVE SAVE FINISH:"
                    << "Device=" << event.deviceNumber
                    << "Channel=" << event.secondaryAddress
                    << "Success=" << success
                    << "DOS Status=" << QString::fromLatin1(ptrDisk->dosStatusText());
            }
            else
            {
                ptrDisk->cancelFileWrite(event.secondaryAddress);
            }
        }

        *ptrChannelState = ChannelState();
        break;

    case IECProtocolEvent::Type::ByteReceived:
        if (event.mode != IECProtocolEvent::Mode::Listen)
            break;

        if (ptrChannelState->type == ChannelType::DosCommand)
        {
            qDebug().noquote()
            << "DOS BYTE RX:"
            << "Device=" << event.deviceNumber
            << "SA=" << event.secondaryAddress
            << "Value=" << QStringLiteral("%1").arg(event.value, 2, 16, QLatin1Char('0'))
            << "Character="
            << (QChar(event.value).isPrint()
                    ? QString(QChar(event.value))
                    : QStringLiteral("."));
        }

        // Direkter 256-Byte-Pufferkanal "#".
        if (ptrChannelState->directBuffer)
        {
            if (ptrChannelState->inputBuffer.size() < 256)
            {
                ptrChannelState->inputBuffer.append(static_cast<char>(event.value));
            }
            else
            {
                ptrChannelState->directBufferOverflow = true;
            }

            break;
        }

        if (ptrChannelState->type == ChannelType::File &&
            ptrChannelState->relativeFile)
        {
            ptrChannelState->inputBuffer.append(static_cast<char>(event.value));
        }
        else if (ptrChannelState->type == ChannelType::File &&
                 ptrChannelState->saveNameReceived &&
                 ptrChannelState->writingFile)
        {
            QByteArray byte;
            byte.append(static_cast<char>(event.value));

            if (!ptrDisk->appendFileWriteData(event.secondaryAddress, byte))
            {
                ptrChannelState->writingFile = false;
                break;
            }

            if (event.eoi && !ptrChannelState->sequentialWrite)
            {
                const bool success =
                    ptrDisk->finishFileWrite(event.secondaryAddress);

                qDebug().noquote()
                    << "DRIVE SAVE FINISH:"
                    << "Device=" << event.deviceNumber
                    << "Channel=" << event.secondaryAddress
                    << "Success=" << success
                    << "DOS Status=" << QString::fromLatin1(ptrDisk->dosStatusText());

                ptrChannelState->writingFile = false;
            }
        }
        else
        {
            ptrChannelState->inputBuffer.append(static_cast<char>(event.value));
        }
        break;

    case IECProtocolEvent::Type::EndOfTransmission:
        if (ptrChannelState->type == ChannelType::DosCommand)
        {
            qDebug().noquote()
            << "DOS COMMAND END:"
            << "Device=" << event.deviceNumber
            << "SA=" << event.secondaryAddress
            << "Mode=" << static_cast<int>(event.mode)
            << "Bytes=" << ptrChannelState->inputBuffer.size()
            << "Command=" << QString::fromLatin1(ptrChannelState->inputBuffer);
        }
        if (event.mode != IECProtocolEvent::Mode::Listen)
            break;

        // PRINT# auf "#" füllt zunächst nur den Puffer.
        // Erst U2/B-W schreibt diesen Puffer auf den Datenträger.
        if (ptrChannelState->directBuffer)
        {
            if ((ptrChannelState->inputBuffer.size() == 255 ||
                 ptrChannelState->inputBuffer.size() == 256) &&
                !ptrChannelState->directBufferOverflow)
            {
                ptrChannelState->blockBuffer = ptrChannelState->inputBuffer;

                // BASIC kann maximal 255 Zeichen in einem String übertragen.
                // Der 256. Byteplatz des DOS-Sektorbuffers wird definiert genullt.
                if (ptrChannelState->blockBuffer.size() == 255)
                    ptrChannelState->blockBuffer.append('\0');

                ptrDisk->setDosStatus(0, QByteArrayLiteral("OK"));
            }
            else
            {
                ptrChannelState->blockBuffer.clear();
                ptrDisk->setDosStatus(25, QByteArrayLiteral("WRITE ERROR"));
            }

            ptrChannelState->inputBuffer.clear();
            ptrChannelState->directBufferOverflow = false;
            break;
        }

        if (ptrChannelState->type == ChannelType::File)
        {
            // Ein REL-Datensatz wird mit UNLISTEN abgeschlossen.
            if (ptrChannelState->relativeFile)
            {
                if (!ptrChannelState->inputBuffer.isEmpty())
                {
                    QByteArray data = ptrChannelState->inputBuffer;
                    ptrChannelState->inputBuffer.clear();

                    // PRINT# hängt normalerweise ein CR an.
                    if (!data.isEmpty() &&
                        static_cast<quint8>(data.back()) == 0x0D)
                    {
                        data.chop(1);
                    }

                    const int writePosition =
                        static_cast<int>(ptrChannelState->relativeBytePosition) - 1;

                    if (writePosition < 0 ||
                        writePosition >= ptrChannelState->relativeRecordLength ||
                        data.size() > ptrChannelState->relativeRecordLength - writePosition)
                    {
                        ptrDisk->setDosStatus(51, QByteArrayLiteral("RECORD OVERFLOW"));
                        break;
                    }

                    QByteArray record(
                        ptrChannelState->relativeRecordLength,
                        '\0');

                    // Bei einem Schreibzugriff mitten im Datensatz müssen
                    // die übrigen Bytes erhalten bleiben.
                    if (writePosition > 0)
                    {
                        if (!ptrDisk->readRelativeRecord(
                                ptrChannelState->fileName,
                                ptrChannelState->relativeRecordNumber,
                                record))
                        {
                            record.fill('\0');
                        }

                        // Ein bisher leerer Datensatz wird durch einen
                        // Schreibzugriff innerhalb des Datensatzes gültig.
                        if (!record.isEmpty() &&
                            static_cast<quint8>(record.at(0)) == 0xFF)
                        {
                            record[0] = '\0';
                        }
                    }

                    // CHR$(255) an Position 1 markiert einen leeren
                    // Datensatz und wird vom Disk-Layer entsprechend erkannt.
                    if (writePosition == 0 &&
                        !data.isEmpty() &&
                        static_cast<quint8>(data.at(0)) == 0xFF)
                    {
                        record.fill('\0');
                        record[0] = static_cast<char>(0xFF);
                    }
                    else if (!data.isEmpty())
                    {
                        record.replace(writePosition, data.size(), data);
                    }

                    if (ptrDisk->writeRelativeRecord(
                            ptrChannelState->fileName,
                            ptrChannelState->relativeRecordNumber,
                            record))
                    {
                        if (ptrChannelState->relativeRecordNumber < 65535)
                            ++ptrChannelState->relativeRecordNumber;

                        ptrChannelState->relativeBytePosition = 1;
                        ptrChannelState->relativeRecordBuffer.clear();
                        ptrChannelState->relativeRecordBufferPosition = 0;
                    }
                }

                break;
            }

            if (!ptrChannelState->saveNameReceived)
            {
                // Nicht trimmen: Das letzte Parameterbyte kann die binäre
                // Record-Länge aus CHR$(...) sein.
                QByteArray fileSpecification = ptrChannelState->inputBuffer;
                ptrChannelState->inputBuffer.clear();

                while (!fileSpecification.isEmpty() &&
                       (fileSpecification.at(0) == '"' ||
                        fileSpecification.at(0) == ' '))
                {
                    fileSpecification.remove(0, 1);
                }

                const QList<QByteArray> parameters =
                    fileSpecification.split(',');

                QByteArray fileName;

                if (!parameters.isEmpty())
                    fileName = parameters.first().trimmed();

                if (fileName.startsWith('"'))
                    fileName.remove(0, 1);

                if (fileName.endsWith('"'))
                    fileName.chop(1);

                bool replaceExistingFile = false;

                if (fileName.left(3).toUpper() == QByteArrayLiteral("@0:"))
                {
                    replaceExistingFile = true;
                    fileName.remove(0, 3);
                }
                else if (fileName.left(2).toUpper() == QByteArrayLiteral("0:"))
                {
                    fileName.remove(0, 2);
                }
                else if (fileName.contains(':'))
                {
                    ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
                    break;
                }

                if (fileName.isEmpty())
                {
                    ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
                    break;
                }

                ptrChannelState->fileName = fileName;

                // "#" öffnet einen direkten 256-Byte-Pufferkanal.
                // Es darf dafür kein normaler File-Writer gestartet werden.
                if (fileName == QByteArrayLiteral("#"))
                {
                    ptrChannelState->directBuffer = true;
                    ptrChannelState->directBufferOverflow = false;
                    ptrChannelState->saveNameReceived = true;
                    ptrChannelState->writingFile = false;
                    ptrChannelState->sequentialWrite = false;
                    ptrChannelState->inputBuffer.clear();
                    ptrChannelState->blockBuffer.clear();
                    ptrChannelState->bufferPosition = 0;

                    ptrDisk->setDosStatus(0, QByteArrayLiteral("OK"));
                    break;
                }

                // Sekundärkanal 0 wird für LOAD verwendet.
                if (event.secondaryAddress == 0)
                    break;

                if (event.secondaryAddress >= 15)
                {
                    ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
                    break;
                }

                bool sequentialFile = false;
                bool readMode = false;
                bool writeMode = false;
                bool relativeRequested = false;
                quint8 requestedRecordLength = 0;

                for (int index = 1; index < parameters.size(); ++index)
                {
                    const QByteArray rawParameter = parameters.at(index);
                    QByteArray parameter = rawParameter.trimmed();

                    if (parameter.startsWith('"'))
                        parameter.remove(0, 1);

                    if (parameter.endsWith('"'))
                        parameter.chop(1);

                    parameter = parameter.toUpper();

                    if (parameter == QByteArrayLiteral("S"))
                    {
                        sequentialFile = true;
                    }
                    else if (parameter == QByteArrayLiteral("R"))
                    {
                        readMode = true;
                    }
                    else if (parameter == QByteArrayLiteral("W"))
                    {
                        writeMode = true;
                    }
                    else if (parameter == QByteArrayLiteral("L"))
                    {
                        if (index + 1 >= parameters.size() ||
                            parameters.at(index + 1).size() != 1)
                        {
                            ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
                            break;
                        }

                        requestedRecordLength =
                            static_cast<quint8>(parameters.at(index + 1).at(0));

                        relativeRequested = true;
                        ++index;
                    }
                }

                if (relativeRequested)
                {
                    if (replaceExistingFile ||
                        sequentialFile ||
                        (readMode && writeMode) ||
                        requestedRecordLength == 0 ||
                        requestedRecordLength > 254)
                    {
                        ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
                        break;
                    }

                    IECFoundryDisk::RelativeFileInfo relativeInfo;

                    if (!ptrDisk->openRelativeFile(
                            fileName,
                            requestedRecordLength,
                            relativeInfo))
                    {
                        break;
                    }

                    ptrChannelState->relativeFile = true;
                    ptrChannelState->saveNameReceived = true;
                    ptrChannelState->relativeRecordLength = relativeInfo.recordLength;
                    ptrChannelState->relativeRecordNumber = 1;
                    ptrChannelState->relativeBytePosition = 1;
                    ptrChannelState->relativeRecordBuffer.clear();
                    ptrChannelState->relativeRecordBufferPosition = 0;

                    break;
                }

                // Auch eine bereits vorhandene REL-Datei kann ohne
                // erneutes ,L,RecordLength geöffnet werden.
                IECFoundryDisk::RelativeFileInfo relativeInfo;

                if (!replaceExistingFile &&
                    !sequentialFile &&
                    ptrDisk->openRelativeFile(fileName, 0, relativeInfo))
                {
                    ptrChannelState->relativeFile = true;
                    ptrChannelState->saveNameReceived = true;
                    ptrChannelState->relativeRecordLength = relativeInfo.recordLength;
                    ptrChannelState->relativeRecordNumber = 1;
                    ptrChannelState->relativeBytePosition = 1;
                    ptrChannelState->relativeRecordBuffer.clear();
                    ptrChannelState->relativeRecordBufferPosition = 0;
                    break;
                }

                if (readMode && writeMode)
                {
                    ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
                    break;
                }

                // Ein expliziter Lesezugriff darf keinen Schreibvorgang starten.
                if (readMode)
                {
                    if (replaceExistingFile)
                    {
                        ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
                        break;
                    }

                    ptrDisk->setDosStatus(0, QByteArrayLiteral("OK"));
                    break;
                }

                if (ptrDisk->beginFileWrite(
                        event.secondaryAddress,
                        fileName,
                        sequentialFile,
                        replaceExistingFile))
                {
                    ptrChannelState->saveNameReceived = true;
                    ptrChannelState->writingFile = true;
                    ptrChannelState->sequentialWrite = sequentialFile;
                }
            }
        }
        else if (ptrChannelState->type == ChannelType::DosCommand)
        {
            if (!ptrChannelState->inputBuffer.isEmpty())
                processDosCommand(event.deviceNumber, ptrDisk, ptrChannelState->inputBuffer);

            ptrChannelState->inputBuffer.clear();
        }
        else if (ptrChannelState->type == ChannelType::BlockWrite)
        {
            if (ptrChannelState->inputBuffer.size() != 256)
            {
                ptrDisk->setDosStatus(25, QByteArrayLiteral("WRITE ERROR"),
                                      ptrChannelState->currentTrack,
                                      ptrChannelState->currentSector);
            }
            else
            {
                ptrDisk->writeSector(
                    ptrChannelState->currentTrack,
                    ptrChannelState->currentSector,
                    ptrChannelState->inputBuffer);
            }

            ptrChannelState->inputBuffer.clear();
        }
        break;

    case IECProtocolEvent::Type::SecondaryAddressReceived:
        // Der DOS-Kanal wird beim LISTEN bereits durch die Sekundäradresse
        // ausgewählt. Ein separates Open-Ereignis kommt dafür nicht immer.
        if (event.mode == IECProtocolEvent::Mode::Listen &&
            event.secondaryAddress == 15 &&
            !ptrChannelState->opened)
        {
            *ptrChannelState = ChannelState();
            ptrChannelState->opened = true;
            ptrChannelState->type = ChannelType::DosCommand;

            qDebug().noquote()
                << "DOS CHANNEL INITIALIZED:"
                << "Device=" << event.deviceNumber
                << "SA=" << event.secondaryAddress;
        }

        if (event.mode != IECProtocolEvent::Mode::Talk)
            break;

        if (event.secondaryAddress == 15)
        {
            if (!ptrDisk->imageValid())
                ptrDisk->setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));

            qDebug().noquote()
                << "DOS STATUS TX:"
                << "Sequence=" << m_lastDosCommandSequence
                << "Device=" << event.deviceNumber
                << "Status=" << ptrDisk->dosStatusText().trimmed();

            response.type = IECProtocolResponse::Type::SendData;
            response.data = ptrDisk->takeDosStatus();
            response.lastBlock = true;
            break;
        }

        // NEU:
        // Ein direkter "#" Kanal ist ausschließlich ein Pufferkanal.
        // Er darf niemals als normale Datei geöffnet bzw. gelesen werden.
        if (ptrChannelState->directBuffer)
            break;

        if (ptrChannelState->type == ChannelType::BlockRead)
        {
            ptrChannelState->readingFile = false;

            if (ptrChannelState->blockBuffer.size() != 256)
            {
                ptrChannelState->blockBuffer.clear();

                if (!ptrDisk->readSector(
                        ptrChannelState->currentTrack,
                        ptrChannelState->currentSector,
                        ptrChannelState->blockBuffer))
                {
                    break;
                }
            }

            if (!prepareNextBlockReadByte(*ptrChannelState, response))
                ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"),
                                      ptrChannelState->currentTrack,
                                      ptrChannelState->currentSector);

            break;
        }

        if (ptrChannelState->type == ChannelType::BlockWrite)
            break;

        if (!ptrDisk->imageValid())
        {
            ptrDisk->setDosStatus(74, QByteArrayLiteral("DRIVE NOT READY"));
            break;
        }

        {
            const QByteArray requestedName =
                ptrChannelState->fileName.trimmed().toUpper();

            if (requestedName == QByteArrayLiteral("$"))
            {
                QByteArray directoryProgram;

                if (!ptrDisk->createDirectoryProgram(directoryProgram))
                    break;

                response.type = IECProtocolResponse::Type::SendData;
                response.data = directoryProgram;
                response.lastBlock = true;
                break;
            }

            if (ptrChannelState->relativeFile)
            {
                prepareNextRelativeRecordByte(
                    ptrDisk,
                    *ptrChannelState,
                    response);

                break;
            }

            // Datei nur beim ersten TALK öffnen.
            // Bei weiteren TALK-Vorgängen bleibt die aktuelle Position erhalten.
            if (!ptrChannelState->fileReadInitialized)
            {
                IECFoundryDisk::FileOpenResult openResult;

                if (!ptrDisk->openFile(requestedName, openResult))
                    break;

                ptrChannelState->fileReadInitialized = true;

                if (openResult.empty)
                {
                    ptrChannelState->readingFile = false;
                    break;
                }

                ptrChannelState->currentTrack = openResult.firstTrack;
                ptrChannelState->currentSector = openResult.firstSector;
                ptrChannelState->readingFile = true;
            }

            if (ptrChannelState->readingFile)
                prepareNextFileBlock(ptrDisk, *ptrChannelState, response);
        }
        break;

    case IECProtocolEvent::Type::RequestNextDataBlock:
        if (event.mode == IECProtocolEvent::Mode::Talk)
        {
            // NEU:
            // Auch Folgeanforderungen dürfen keinen Datenstrom
            // für einen direkten "#" Pufferkanal starten.
            if (ptrChannelState->directBuffer)
                break;

            if (ptrChannelState->type == ChannelType::BlockRead)
            {
                prepareNextBlockReadByte(*ptrChannelState, response);
            }
            else if (ptrChannelState->relativeFile)
            {
                prepareNextRelativeRecordByte(
                    ptrDisk,
                    *ptrChannelState,
                    response);
            }
            else if (ptrChannelState->readingFile)
            {
                prepareNextFileBlock(ptrDisk, *ptrChannelState, response);
            }
        }
        break;

    case IECProtocolEvent::Type::DeviceDeselected:
        // Geöffnete Kanäle bleiben über UNLISTEN und UNTALK hinweg erhalten.
        break;
    }
}


void IECFoundryDrive::collectDiskEvents()
{
    for (int slotIndex = 0; slotIndex < m_disks.size(); ++slotIndex)
    {
        IECFoundryDisk* ptrDisk = m_disks.at(slotIndex);

        const quint8 deviceNumber =
            static_cast<quint8>(m_configuration.startDeviceNumber() + slotIndex);

        QQueue<IECDriveImageEvent> imageEvents = ptrDisk->takeImageEvents();

        while (!imageEvents.isEmpty())
        {
            IECDriveImageEvent imageEvent = imageEvents.dequeue();

            imageEvent.deviceId = id();
            imageEvent.deviceNumber = deviceNumber;

            m_events.append(IECDeviceEventPtr(
                new IECDriveImageEvent(imageEvent)));
        }

        QQueue<IECFoundryDisk::SectorAccessStatus> diskEvents =
            ptrDisk->takeSectorAccessEvents();

        while (!diskEvents.isEmpty())
        {
            const IECFoundryDisk::SectorAccessStatus status =
                diskEvents.dequeue();

            QSharedPointer<IECDriveAccessEvent> event(
                new IECDriveAccessEvent());

            event->deviceId = id();
            event->deviceNumber = deviceNumber;
            event->operation =
                status.operation == IECFoundryDisk::SectorAccessOperation::Read
                    ? IECDriveAccessEvent::Operation::Read
                    : IECDriveAccessEvent::Operation::Write;
            event->track = status.track;
            event->sector = status.sector;
            event->success = status.success;
            event->errorMessage = status.errorMessage;

            m_events.append(event);
        }
    }
}


IECDeviceEventList IECFoundryDrive::takeEvents()
{
    collectDiskEvents();

    IECDeviceEventList events;
    events.swap(m_events);

    return events;
}


bool IECFoundryDrive::prepareNextFileBlock(
    IECFoundryDisk* ptrDisk,
    ChannelState& channelState,
    IECProtocolResponse& response)
{
    if (ptrDisk == nullptr || !channelState.readingFile)
        return false;

    // Erst einen neuen Sektor lesen, wenn der bisherige vollständig
    // an den IEC-Talker übertragen wurde.
    if (channelState.fileBuffer.isEmpty())
    {
        IECFoundryDisk::FileDataBlock block;

        if (!ptrDisk->readFileBlock(
                channelState.currentTrack,
                channelState.currentSector,
                block))
        {
            channelState.readingFile = false;
            return false;
        }

        if (block.data.isEmpty())
        {
            channelState.readingFile = false;
            return false;
        }

        channelState.fileBuffer = block.data;
        channelState.fileBufferPosition = 0;
        channelState.fileReadLastBlock = block.isLast;
        channelState.fileNextTrack = block.nextTrack;
        channelState.fileNextSector = block.nextSector;
    }

    if (channelState.fileBufferPosition < 0 ||
        channelState.fileBufferPosition >= channelState.fileBuffer.size())
    {
        channelState.readingFile = false;
        return false;
    }

    // Immer nur ein Byte übertragen. Dadurch bleibt die Position
    // auch erhalten, wenn BASIC INPUT# bereits bei CR abbricht.
    response.type = IECProtocolResponse::Type::SendData;
    response.data = channelState.fileBuffer.mid(
        channelState.fileBufferPosition, 1);

    ++channelState.fileBufferPosition;

    const bool sectorFinished =
        channelState.fileBufferPosition >= channelState.fileBuffer.size();

    // EOI darf ausschließlich beim letzten Byte der gesamten Datei
    // signalisiert werden, nicht am Ende eines normalen Sektors.
    response.lastBlock =
        channelState.fileReadLastBlock && sectorFinished;

    if (sectorFinished)
    {
        if (channelState.fileReadLastBlock)
        {
            channelState.readingFile = false;
        }
        else
        {
            // Erst jetzt auf den nächsten Sektor umschalten.
            channelState.currentTrack = channelState.fileNextTrack;
            channelState.currentSector = channelState.fileNextSector;

            channelState.fileBuffer.clear();
            channelState.fileBufferPosition = 0;
        }
    }

    return true;
}


void IECFoundryDrive::processDosCommand(
    const quint8 deviceNumber,
    IECFoundryDisk* ptrDisk,
    const QByteArray& command)
{
    ++m_dosCommandSequence;
    m_lastDosCommandSequence = m_dosCommandSequence;

    if (ptrDisk == nullptr)
        return;

    const QByteArray normalizedCommand =
        command.trimmed().toUpper();

    const int separatorPosition =
        normalizedCommand.indexOf(':');

    if (separatorPosition > 0)
    {
        const QByteArray commandName =
            normalizedCommand.left(separatorPosition);

        const QByteArray arguments =
            normalizedCommand.mid(separatorPosition + 1);

        if (commandName == QByteArrayLiteral("S") ||
            commandName == QByteArrayLiteral("S0") ||
            commandName == QByteArrayLiteral("SCRATCH") ||
            commandName == QByteArrayLiteral("SCRATCH0"))
        {
            QList<QByteArray> fileNamePatterns =
                arguments.split(',');

            for (QByteArray& pattern : fileNamePatterns)
                pattern = pattern.trimmed();

            ptrDisk->scratchFiles(fileNamePatterns);
            return;
        }

        if (commandName == QByteArrayLiteral("R") ||
            commandName == QByteArrayLiteral("R0") ||
            commandName == QByteArrayLiteral("RENAME") ||
            commandName == QByteArrayLiteral("RENAME0"))
        {
            const int equalsPosition = arguments.indexOf('=');

            if (equalsPosition <= 0 ||
                equalsPosition >= arguments.size() - 1 ||
                arguments.indexOf('=', equalsPosition + 1) >= 0)
            {
                ptrDisk->setDosStatus(
                    30,
                    QByteArrayLiteral("SYNTAX ERROR"));
                return;
            }

            const QByteArray newFileName =
                arguments.left(equalsPosition).trimmed();

            const QByteArray oldFileName =
                arguments.mid(equalsPosition + 1).trimmed();

            ptrDisk->renameFile(newFileName, oldFileName);
            return;
        }
        if (commandName == QByteArrayLiteral("C") ||
            commandName == QByteArrayLiteral("C0") ||
            commandName == QByteArrayLiteral("COPY") ||
            commandName == QByteArrayLiteral("COPY0"))
        {
            const int equalsPosition = arguments.indexOf('=');

            if (equalsPosition <= 0 ||
                equalsPosition >= arguments.size() - 1 ||
                arguments.indexOf('=', equalsPosition + 1) >= 0)
            {
                ptrDisk->setDosStatus(
                    30,
                    QByteArrayLiteral("SYNTAX ERROR"));
                return;
            }

            QByteArray newFileName =
                arguments.left(equalsPosition).trimmed();

            if (newFileName.startsWith('"'))
                newFileName.remove(0, 1);

            if (newFileName.endsWith('"'))
                newFileName.chop(1);

            if (newFileName.startsWith("0:"))
                newFileName.remove(0, 2);
            else if (newFileName.contains(':'))
            {
                ptrDisk->setDosStatus(
                    30,
                    QByteArrayLiteral("SYNTAX ERROR"));
                return;
            }

            QList<QByteArray> sourceFileNames =
                arguments.mid(equalsPosition + 1).split(',');

            if (sourceFileNames.isEmpty() ||
                sourceFileNames.size() > 4)
            {
                ptrDisk->setDosStatus(
                    30,
                    QByteArrayLiteral("SYNTAX ERROR"));
                return;
            }

            for (QByteArray& sourceFileName : sourceFileNames)
            {
                sourceFileName = sourceFileName.trimmed();

                if (sourceFileName.startsWith('"'))
                    sourceFileName.remove(0, 1);

                if (sourceFileName.endsWith('"'))
                    sourceFileName.chop(1);

                if (sourceFileName.startsWith("0:"))
                    sourceFileName.remove(0, 2);
                else if (sourceFileName.contains(':'))
                {
                    ptrDisk->setDosStatus(
                        30,
                        QByteArrayLiteral("SYNTAX ERROR"));
                    return;
                }

                if (sourceFileName.isEmpty())
                {
                    ptrDisk->setDosStatus(
                        30,
                        QByteArrayLiteral("SYNTAX ERROR"));
                    return;
                }
            }

            // Quelldateien dürfen während COPY nicht geöffnet sein.
            for (quint8 channel = 0; channel < 15; ++channel)
            {
                ChannelState* ptrOpenChannel =
                    findChannelState(deviceNumber, channel);

                if (ptrOpenChannel == nullptr ||
                    !ptrOpenChannel->opened ||
                    ptrOpenChannel->fileName.isEmpty())
                {
                    continue;
                }

                const QByteArray openFileName =
                    ptrOpenChannel->fileName.toUpper();

                for (const QByteArray& sourceFileName : sourceFileNames)
                {
                    if (openFileName == sourceFileName.toUpper())
                    {
                        ptrDisk->setDosStatus(
                            60,
                            QByteArrayLiteral("WRITE FILE OPEN"));
                        return;
                    }
                }
            }

            ptrDisk->copyFiles(newFileName, sourceFileNames);
            return;
        }
        if (commandName == QByteArrayLiteral("N") ||
            commandName == QByteArrayLiteral("N0") ||
            commandName == QByteArrayLiteral("NEW") ||
            commandName == QByteArrayLiteral("NEW0"))
        {
            const QList<QByteArray> parameters =
                arguments.split(',');

            if (parameters.size() != 2)
            {
                ptrDisk->setDosStatus(
                    30,
                    QByteArrayLiteral("SYNTAX ERROR"));
                return;
            }

            const QByteArray diskName =
                parameters.at(0).trimmed();

            const QByteArray diskId =
                parameters.at(1).trimmed();

            ptrDisk->formatDisk(diskName, diskId);
            return;
        }
    }

    processDosCommandInternal(deviceNumber, ptrDisk, command);
}

void IECFoundryDrive::processDosCommandInternal(
    const quint8 deviceNumber,
    IECFoundryDisk* ptrDisk,
    const QByteArray& command)
{
    if (ptrDisk == nullptr)
        return;

    // REL Position:
    // P + CHR$(channel + 96) + record low + record high [+ position]
    if (!command.isEmpty() && command.at(0) == 'P')
    {
        if (command.size() != 4 && command.size() != 5)
        {
            ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
            return;
        }

        const quint8 channelCode = static_cast<quint8>(command.at(1));

        if (channelCode < 96 || channelCode > 110)
        {
            ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
            return;
        }

        const quint8 channel = static_cast<quint8>(channelCode - 96);

        ChannelState* ptrDataChannelState =
            findChannelState(deviceNumber, channel);

        if (ptrDataChannelState == nullptr ||
            !ptrDataChannelState->opened ||
            !ptrDataChannelState->relativeFile)
        {
            ptrDisk->setDosStatus(70, QByteArrayLiteral("NO CHANNEL"));
            return;
        }

        const quint16 recordNumber =
            static_cast<quint8>(command.at(2)) |
            (static_cast<quint16>(
                 static_cast<quint8>(command.at(3))) << 8);

        const quint8 bytePosition =
            command.size() == 5
                ? static_cast<quint8>(command.at(4))
                : 1;

        if (recordNumber == 0 ||
            bytePosition == 0 ||
            bytePosition > ptrDataChannelState->relativeRecordLength)
        {
            ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
            return;
        }

        ptrDataChannelState->relativeRecordNumber = recordNumber;
        ptrDataChannelState->relativeBytePosition = bytePosition;
        ptrDataChannelState->relativeRecordBuffer.clear();
        ptrDataChannelState->relativeRecordBufferPosition = 0;

        QByteArray record;

        if (ptrDisk->readRelativeRecord(
                ptrDataChannelState->fileName,
                recordNumber,
                record))
        {
            ptrDisk->setDosStatus(0, QByteArrayLiteral("OK"));
        }
        else
        {
            ptrDisk->setDosStatus(50, QByteArrayLiteral("RECORD NOT PRESENT"));
        }

        return;
    }

    const QByteArray normalizedCommand = command.trimmed().toUpper();

    // INITIALIZE
    if (normalizedCommand == QByteArrayLiteral("I") ||
        normalizedCommand == QByteArrayLiteral("I0"))
    {
        for (quint8 channel = 0; channel < 15; ++channel)
        {
            ChannelState* ptrChannelState =
                findChannelState(deviceNumber, channel);

            if (ptrChannelState == nullptr)
                continue;

            if (ptrChannelState->writingFile)
                ptrDisk->cancelFileWrite(channel);

            *ptrChannelState = ChannelState();
        }

        ptrDisk->setDosStatus(0, QByteArrayLiteral("OK"));
        return;
    }

    // VALIDATE
    if (normalizedCommand == QByteArrayLiteral("V") ||
        normalizedCommand == QByteArrayLiteral("V0") ||
        normalizedCommand == QByteArrayLiteral("VALIDATE") ||
        normalizedCommand == QByteArrayLiteral("VALIDATE0"))
    {
        ptrDisk->validateDisk();
        return;
    }

    const int separatorPosition = normalizedCommand.indexOf(':');

    if (separatorPosition <= 0)
    {
        ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return;
    }

    const QByteArray commandName =
        normalizedCommand.left(separatorPosition);

    QByteArray arguments =
        normalizedCommand.mid(separatorPosition + 1);

    const bool bufferPointerCommand =
        commandName == QByteArrayLiteral("B-P");

    const bool blockAllocateCommand =
        commandName == QByteArrayLiteral("B-A");

    ChannelType channelType = ChannelType::None;

    if (commandName == QByteArrayLiteral("U1") ||
        commandName == QByteArrayLiteral("B-R"))
    {
        channelType = ChannelType::BlockRead;
    }
    else if (commandName == QByteArrayLiteral("U2") ||
             commandName == QByteArrayLiteral("B-W"))
    {
        channelType = ChannelType::BlockWrite;
    }
    else if (!bufferPointerCommand && !blockAllocateCommand)
    {
        ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return;
    }

    arguments.replace(',', ' ');

    const QList<QByteArray> rawParameters = arguments.split(' ');
    QList<quint8> parameters;

    for (const QByteArray& rawParameter : rawParameters)
    {
        const QByteArray parameter = rawParameter.trimmed();

        if (parameter.isEmpty())
            continue;

        bool conversionOk = false;
        const uint value = parameter.toUInt(&conversionOk, 10);

        if (!conversionOk || value > 255)
        {
            ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
            return;
        }

        parameters.append(static_cast<quint8>(value));
    }

    // BLOCK-ALLOCATE: drive, track, sector
    if (blockAllocateCommand)
    {
        if (parameters.size() != 3)
        {
            ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
            return;
        }

        const quint8 drive = parameters.at(0);
        const quint8 track = parameters.at(1);
        const quint8 sector = parameters.at(2);

        if (drive != 0)
        {
            ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
            return;
        }

        ptrDisk->allocateDiskSector(track, sector);
        return;
    }

    const int expectedParameterCount =
        bufferPointerCommand ? 2 : 4;

    if (parameters.size() != expectedParameterCount)
    {
        ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return;
    }

    const quint8 channel = parameters.at(0);

    if (channel >= 15)
    {
        ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return;
    }

    ChannelState* ptrDataChannelState =
        findChannelState(deviceNumber, channel);

    if (ptrDataChannelState == nullptr ||
        !ptrDataChannelState->opened ||
        !ptrDataChannelState->directBuffer)
    {
        ptrDisk->setDosStatus(70, QByteArrayLiteral("NO CHANNEL"));
        return;
    }

    if (bufferPointerCommand)
    {
        if (ptrDataChannelState->type != ChannelType::BlockRead &&
            ptrDataChannelState->type != ChannelType::BlockWrite)
        {
            ptrDisk->setDosStatus(70, QByteArrayLiteral("NO CHANNEL"));
            return;
        }

        ptrDataChannelState->bufferPosition = parameters.at(1);

        ptrDisk->setDosStatus(0, QByteArrayLiteral("OK"));
        return;
    }

    const quint8 drive = parameters.at(1);
    const quint8 track = parameters.at(2);
    const quint8 sector = parameters.at(3);

    if (drive != 0)
    {
        ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
        return;
    }

    ptrDataChannelState->type = channelType;
    ptrDataChannelState->readingFile = false;
    ptrDataChannelState->fileReadInitialized = false;
    ptrDataChannelState->writingFile = false;
    ptrDataChannelState->sequentialWrite = false;
    ptrDataChannelState->saveNameReceived = true;
    ptrDataChannelState->fileName.clear();
    ptrDataChannelState->inputBuffer.clear();
    ptrDataChannelState->bufferPosition = 0;
    ptrDataChannelState->currentTrack = track;
    ptrDataChannelState->currentSector = sector;

    if (channelType == ChannelType::BlockRead)
    {
        ptrDataChannelState->blockBuffer.clear();
        ptrDisk->setDosStatus(0, QByteArrayLiteral("OK"));
        return;
    }

    // U2/B-W schreibt den zuvor mit PRINT# gefüllten Puffer.
    if (ptrDataChannelState->blockBuffer.size() != 256)
    {
        ptrDisk->setDosStatus(
            25,
            QByteArrayLiteral("WRITE ERROR"),
            track,
            sector);
        return;
    }

    if (!ptrDisk->writeSector(
            track,
            sector,
            ptrDataChannelState->blockBuffer))
    {
        return;
    }

    ptrDataChannelState->bufferPosition = 0;
}

bool IECFoundryDrive::prepareNextBlockReadByte(
    ChannelState& channelState,
    IECProtocolResponse& response)
{
    if (channelState.blockBuffer.size() != 256)
        return false;

    if (channelState.bufferPosition < 0 ||
        channelState.bufferPosition >= channelState.blockBuffer.size())
    {
        return false;
    }

    response.type = IECProtocolResponse::Type::SendData;
    response.data = channelState.blockBuffer.mid(channelState.bufferPosition, 1);

    ++channelState.bufferPosition;

    response.lastBlock = channelState.bufferPosition >= channelState.blockBuffer.size();

    return true;
}

bool IECFoundryDrive::prepareNextRelativeRecordByte(
    IECFoundryDisk* ptrDisk,
    ChannelState& channelState,
    IECProtocolResponse& response)
{
    if (ptrDisk == nullptr ||
        !channelState.relativeFile ||
        channelState.relativeRecordLength == 0 ||
        channelState.relativeRecordNumber == 0)
    {
        return false;
    }

    if (channelState.relativeRecordBuffer.isEmpty())
    {
        QByteArray record;

        if (!ptrDisk->readRelativeRecord(
                channelState.fileName,
                channelState.relativeRecordNumber,
                record))
        {
            return false;
        }

        if (record.size() != channelState.relativeRecordLength)
        {
            ptrDisk->setDosStatus(66, QByteArrayLiteral("ILLEGAL TRACK OR SECTOR"));
            return false;
        }

        if (channelState.relativeBytePosition == 0 ||
            channelState.relativeBytePosition > channelState.relativeRecordLength)
        {
            ptrDisk->setDosStatus(30, QByteArrayLiteral("SYNTAX ERROR"));
            return false;
        }

        channelState.relativeRecordBuffer = record;
        channelState.relativeRecordBufferPosition =
            static_cast<int>(channelState.relativeBytePosition) - 1;
    }

    if (channelState.relativeRecordBufferPosition < 0 ||
        channelState.relativeRecordBufferPosition >= channelState.relativeRecordBuffer.size())
    {
        channelState.relativeRecordBuffer.clear();
        channelState.relativeRecordBufferPosition = 0;
        ptrDisk->setDosStatus(50, QByteArrayLiteral("RECORD NOT PRESENT"));
        return false;
    }

    response.type = IECProtocolResponse::Type::SendData;
    response.data = channelState.relativeRecordBuffer.mid(
        channelState.relativeRecordBufferPosition,
        1);

    ++channelState.relativeRecordBufferPosition;
    ++channelState.relativeBytePosition;

    response.lastBlock =
        channelState.relativeRecordBufferPosition >=
        channelState.relativeRecordBuffer.size();

    if (response.lastBlock)
    {
        channelState.relativeRecordBuffer.clear();
        channelState.relativeRecordBufferPosition = 0;

        if (channelState.relativeRecordNumber < 65535)
            ++channelState.relativeRecordNumber;

        channelState.relativeBytePosition = 1;
    }

    return true;
}
