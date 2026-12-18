cmake_minimum_required(VERSION 3.19)

project(C64Foundry
    VERSION 0.1.0
    LANGUAGES CXX
)

add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
    -Werror
)

find_package(Qt6 6.6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    LinguistTools
    Test
)

qt_standard_project_setup()


# -----------------------------------------------------------------------------
# C64Foundry Project
# -----------------------------------------------------------------------------
add_library(C64FoundryProject STATIC
    Project/Project.h Project/Project.cpp
    Project/ProjectTypes.h
    Project/ProjectDeclaration.h Project/ProjectDeclaration.cpp

    Project/ProjectSource.h Project/ProjectSource.cpp
    Project/ProjectExecutable.h Project/ProjectExecutable.cpp
    Project/ProjectDisk.h Project/ProjectDisk.cpp
    Project/ProjectRunStep.h Project/ProjectRunStep.cpp
    Project/ProjectRun.h Project/ProjectRun.cpp

    Project/ProjectParser.h Project/ProjectParser.cpp
    Project/ProjectWriter.h Project/ProjectWriter.cpp
    Project/ProjectReplacementFileParser.h Project/ProjectReplacementFileParser.cpp
)

target_include_directories(C64FoundryProject
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(C64FoundryProject
    PUBLIC
        Qt6::Core
)


# -----------------------------------------------------------------------------
# C64Foundry Language
# -----------------------------------------------------------------------------
add_library(C64FoundryLanguage STATIC
    Language/LanguagePlugin.h
    Language/LanguagePluginManager.h Language/LanguagePluginManager.cpp
)

target_include_directories(C64FoundryLanguage
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(C64FoundryLanguage
    PUBLIC
        Qt6::Core
        Qt6::Gui
)


# -----------------------------------------------------------------------------
# C64Foundry BASIC Language Plugin
# -----------------------------------------------------------------------------
add_library(C64FoundryBasic MODULE
    Plugins/C64FoundryBasic/C64FoundryBasicPlugin.h
    Plugins/C64FoundryBasic/C64FoundryBasicPlugin.cpp
    Plugins/C64FoundryBasic/BasicLanguageDefinition.h Plugins/C64FoundryBasic/BasicLanguageDefinition.cpp
    Plugins/C64FoundryBasic/BasicSyntaxHighlighter.h Plugins/C64FoundryBasic/BasicSyntaxHighlighter.cpp
    Plugins/C64FoundryBasic/BasicPreProcessor.h Plugins/C64FoundryBasic/BasicPreProcessor.cpp
    Plugins/C64FoundryBasic/BasicSyntaxChecker.h Plugins/C64FoundryBasic/BasicSyntaxChecker.cpp
    Plugins/C64FoundryBasic/BasicCompiler.h Plugins/C64FoundryBasic/BasicCompiler.cpp
    Plugins/C64FoundryBasic/BasicTokenizer.h Plugins/C64FoundryBasic/BasicTokenizer.cpp
)

target_link_libraries(C64FoundryBasic
    PRIVATE
        C64FoundryLanguage
        C64FoundryProject
        Qt6::Core
        Qt6::Gui
)

set_target_properties(C64FoundryBasic PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/Plugins"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/Plugins"
)



# -----------------------------------------------------------------------------
# C64Foundry Core
# -----------------------------------------------------------------------------
add_library(C64FoundryCore STATIC
    C64/C64Machine.h C64/C64Machine.cpp    
    C64/C64Timing.h
    C64/VideoFrameSource.h
    C64/C64ROMSet.h C64/C64ROMSet.cpp

    C64/CPU/MOS6510.h C64/CPU/MOS6510.cpp
    C64/CPU/MOS6510Instruction.h
    C64/CPU/MOS6510InstructionTable.h C64/CPU/MOS6510InstructionTable.cpp
    C64/CPU/MOS6510MicroOperation.h
    C64/CPU/MOS6510StatusRegister.h

    C64/CIA/MOS6526Port.h
    C64/CIA/MOS6526.h C64/CIA/MOS6526.cpp
    C64/CIA/C64CIA1Port.h C64/CIA/C64CIA1Port.cpp
    C64/CIA/C64CIA2Port.h C64/CIA/C64CIA2Port.cpp

    C64/Bus/C64Bus.h C64/Bus/C64Bus.cpp

    C64/IO/C64IODevice.h
    C64/IO/C64IODeviceResponse.h
    C64/IO/C64IODeviceRequest.h
    C64/IO/C64IODeviceSystemRequest.h C64/IO/C64IODeviceSystemRequest.cpp
    C64/IO/C64IODeviceSystemResponse.h
    C64/IO/C64IODeviceSystem.h C64/IO/C64IODeviceSystem.cpp
    C64/IO/C64IODeviceConfiguration.h C64/IO/C64IODeviceConfiguration.cpp
    C64/IO/C64IODeviceConfigurationValidator.h C64/IO/C64IODeviceConfigurationValidator.cpp
    C64/IO/C64IODeviceManager.h C64/IO/C64IODeviceManager.cpp
    C64/IO/FoundryControl.h C64/IO/FoundryControl.cpp
    C64/IO/FoundryControlConfiguration.h C64/IO/FoundryControlConfiguration.cpp
    C64/IO/GeoRAM.h C64/IO/GeoRAM.cpp
    C64/IO/GeoRAMConfiguration.h C64/IO/GeoRAMConfiguration.cpp

    C64/UserPort/UserPortBus.h C64/UserPort/UserPortBus.cpp

    C64/Memory/C64Memory.h C64/Memory/C64Memory.cpp
    C64/Memory/RAM.h C64/Memory/RAM.cpp
    C64/Memory/ROM.h C64/Memory/ROM.cpp
    C64/Memory/ColorRAM.h C64/Memory/ColorRAM.cpp

    C64/VIC-II/VIC-II.h C64/VIC-II/VIC-II.cpp

    C64/Input/C64Keyboard.h C64/Input/C64Keyboard.cpp

    C64/IEC/IECDeviceManager.h C64/IEC/IECDeviceManager.cpp
    C64/IEC/IECDeviceFactory.h C64/IEC/IECDeviceFactory.cpp
    C64/IEC/IECDevice.h C64/IEC/IECDevice.cpp
    C64/IEC/IECDeviceEvent.h
    C64/IEC/IECDeviceRequest.h C64/IEC/IECDeviceRequest.cpp
    C64/IEC/IECDeviceResponse.h
    C64/IEC/IECDeviceConfiguration.h C64/IEC/IECDeviceConfiguration.cpp
    C64/IEC/IECConfigurationValidator.h C64/IEC/IECConfigurationValidator.cpp

    C64/IEC/IECRequest.h C64/IEC/IECResponse.h
    C64/IEC/IECBus.h C64/IEC/IECBus.cpp
    C64/IEC/IECProtocol.h C64/IEC/IECProtocol.cpp
    C64/IEC/IECProtocolEvent.h
    C64/IEC/IECSystem.h C64/IEC/IECSystem.cpp
    C64/IEC/IECSystemEvent.h
    C64/IEC/IECSystemRequest.h C64/IEC/IECSystemRequest.cpp
    C64/IEC/IECSystemResponse.h

    C64/IEC/IECPrinter.h C64/IEC/IECPrinter.cpp
    C64/IEC/IECAsciiPrinter.h C64/IEC/IECAsciiPrinter.cpp
    C64/IEC/IECAsciiPrinterConfiguration.h C64/IEC/IECAsciiPrinterConfiguration.cpp

    C64/IEC/IECFoundryDrive.h C64/IEC/IECFoundryDrive.cpp
    C64/IEC/IECFoundryDriveConfiguration.h C64/IEC/IECFoundryDriveConfiguration.cpp
    C64/IEC/IECFoundryDisk.h C64/IEC/IECFoundryDisk.cpp
    C64/IEC/IECFoundryDiskConfiguration.h C64/IEC/IECFoundryDiskConfiguration.cpp
)

target_include_directories(C64FoundryCore
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(C64FoundryCore
    PUBLIC
        Qt6::Core
)

# -----------------------------------------------------------------------------
# C64Foundry Application
# -----------------------------------------------------------------------------
qt_add_executable(C64Foundry
    WIN32 MACOSX_BUNDLE

    App/main.cpp

    App/MainWindow.h App/MainWindow.cpp App/MainWindow.ui

    Configuration/ConfigurationManager.h Configuration/ConfigurationManager.cpp
    Configuration/ConfigurationStorage.h Configuration/ConfigurationStorage.cpp
    Configuration/C64Configuration.h
    Configuration/HostPlatform.h Configuration/HostPlatform.cpp
    Configuration/ROMSetDetector.h Configuration/ROMSetDetector.cpp
    Configuration/C64KeyboardConfiguration.h Configuration/C64KeyboardConfiguration.cpp
    Configuration/C64KeyboardDefaults.h Configuration/C64KeyboardDefaults.cpp

    Gui/Editor/LineNumberArea.h Gui/Editor/LineNumberArea.cpp
    Gui/Editor/CodeEditor.h Gui/Editor/CodeEditor.cpp

    Gui/Project/ProjectExplorer.h Gui/Project/ProjectExplorer.cpp
    Gui/Project/ProjectExplorerModel.h Gui/Project/ProjectExplorerModel.cpp
    Gui/Project/ProjectEditorController.h Gui/Project/ProjectEditorController.cpp
    Gui/Project/ProjectBuildController.h Gui/Project/ProjectBuildController.cpp
    Gui/Project/ProjectRunController.h Gui/Project/ProjectRunController.cpp

    Gui/Emulator/EmulatorControlWidget.h Gui/Emulator/EmulatorControlWidget.cpp Gui/Emulator/EmulatorControlWidget.ui

    Gui/Keyboard/C64KeyboardWidget.h Gui/Keyboard/C64KeyboardWidget.cpp
    Gui/Keyboard/C64KeyboardModifiers.h
    Gui/Keyboard/C64KeyboardKeyLabel.h
    Gui/Keyboard/C64KeyboardSymbol.h
    Gui/Keyboard/C64KeyboardLayout.h Gui/Keyboard/C64KeyboardLayout.cpp
    Gui/Keyboard/C64KeyboardKey.h Gui/Keyboard/C64KeyboardKey.cpp
    Gui/Keyboard/C64KeyboardSymbolData.h Gui/Keyboard/C64KeyboardSymbolData.cpp
    Gui/Keyboard/C64KeyboardSymbolPainter.h Gui/Keyboard/C64KeyboardSymbolPainter.cpp

    Gui/Video/VideoWindowWidget.h Gui/Video/VideoWindowWidget.cpp

    Gui/IO/IODeviceManagerWidget.h Gui/IO/IODeviceManagerWidget.cpp Gui/IO/IODeviceManagerWidget.ui
    Gui/IO/IODeviceRowWidget.h Gui/IO/IODeviceRowWidget.cpp
    Gui/IO/FoundryControlRowWidget.h Gui/IO/FoundryControlRowWidget.cpp Gui/IO/FoundryControlRowWidget.ui
    Gui/IO/GeoRAMRowWidget.h Gui/IO/GeoRAMRowWidget.cpp Gui/IO/GeoRAMRowWidget.ui
    Gui/IO/GeoRAMSettingsDialog.h Gui/IO/GeoRAMSettingsDialog.cpp Gui/IO/GeoRAMSettingsDialog.ui

    Gui/IEC/IECDeviceManagerWidget.h Gui/IEC/IECDeviceManagerWidget.cpp Gui/IEC/IECDeviceManagerWidget.ui
    Gui/IEC/IECDeviceRowWidget.h Gui/IEC/IECDeviceRowWidget.cpp
    Gui/IEC/IECAsciiPrinterRowWidget.h Gui/IEC/IECAsciiPrinterRowWidget.cpp Gui/IEC/IECAsciiPrinterRowWidget.ui    
    Gui/IEC/IECFoundryDriveRowWidget.h Gui/IEC/IECFoundryDriveRowWidget.cpp Gui/IEC/IECFoundryDriveRowWidget.ui
    Gui/IEC/IECFoundryDiskRowWidget.h Gui/IEC/IECFoundryDiskRowWidget.cpp Gui/IEC/IECFoundryDiskRowWidget.ui
    Gui/IEC/IECActivityLEDWidget.h Gui/IEC/IECActivityLEDWidget.cpp
    Gui/IEC/IECOperationStatusWidget.h Gui/IEC/IECOperationStatusWidget.cpp
    Gui/IEC/IECAsciiPrinterSettingsDialog.h Gui/IEC/IECAsciiPrinterSettingsDialog.cpp Gui/IEC/IECAsciiPrinterSettingsDialog.ui
    Gui/IEC/IECFoundryDriveSettingsDialog.h Gui/IEC/IECFoundryDriveSettingsDialog.cpp Gui/IEC/IECFoundryDriveSettingsDialog.ui

    Gui/IEC/IECPrinterOutputDockWidget.h Gui/IEC/IECPrinterOutputDockWidget.cpp Gui/IEC/IECPrinterOutputDockWidget.ui
    Gui/IEC/IECAsciiPrinterOutputWidget.h Gui/IEC/IECAsciiPrinterOutputWidget.cpp Gui/IEC/IECAsciiPrinterOutputWidget.ui

    Emulator/EmulatorRequest.h
    Emulator/EmulatorResponse.h

    Emulator/EmulatorTypes.h
    Emulator/EmulationTime.h
    Emulator/EmulationClock.h Emulator/EmulationClock.cpp
    Emulator/EmulationScheduler.h Emulator/EmulationScheduler.cpp
    Emulator/EmulatorController.h Emulator/EmulatorController.cpp
    Emulator/EmulatorThread.h Emulator/EmulatorThread.cpp
    Emulator/EmulatorWorker.h Emulator/EmulatorWorker.cpp
    Emulator/EmulatorIODeviceEvent.h
    Emulator/EmulatorIECDeviceEvent.h

    Input/InputEvent.h
    Input/Keyboard/KeyboardController.h Input/Keyboard/KeyboardController.cpp

    Output/Video/VideoController.h Output/Video/VideoController.cpp
    Output/Video/VideoWorker.h Output/Video/VideoWorker.cpp
    Output/Video/VideoThread.h Output/Video/VideoThread.cpp

    Storage/PRG/C64PRGFile.h Storage/PRG/C64PRGFile.cpp

    Resources/C64Foundry.qrc
)

target_include_directories(C64Foundry
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

set_target_properties(C64Foundry PROPERTIES
    AUTORCC ON
)

target_link_libraries(C64Foundry
    PRIVATE
        C64FoundryProject
        C64FoundryLanguage
        C64FoundryCore
        Qt6::Core
        Qt6::Widgets
)

qt_add_translations(
    TARGETS C64Foundry
    TS_FILES C64Foundry_de_DE.ts
)

target_link_libraries(C64Foundry
    PRIVATE
        Qt6::Core
        Qt6::Widgets
)

# -----------------------------------------------------------------------------
# Installation
# -----------------------------------------------------------------------------
install(TARGETS C64Foundry
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(TARGETS C64FoundryBasic
    LIBRARY DESTINATION "${CMAKE_INSTALL_BINDIR}/Plugins"
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}/Plugins"
)

qt_generate_deploy_app_script(
    TARGET C64Foundry
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

# -----------------------------------------------------------------------------
# Tests
# -----------------------------------------------------------------------------
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(Tests EXCLUDE_FROM_ALL)
endif()
