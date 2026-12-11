
# Work Package: Project System

**Status:** Implemented foundation; Run configuration extension in progress  
**Priority:** Current  
**Related:** [C64Foundry Architecture](../architecture/ARCHITECTURE.md)  
**Project format:** [Project File Format](../architecture/PROJECT-FILE-FORMAT.md)

## 1. Goal

The Project System provides the project model and project-file infrastructure for the integrated C64 development environment.

It manages source groups, executable targets, disk image targets and named Run configurations.

The Project System is independent of Qt Widgets and the Language plugin system. It provides the shared project representation used by the GUI and future command-line tools.

## 2. Implemented foundation

The current implementation includes:

1. An in-memory project model.
2. Project declarations with preserved declaration order.
3. Source groups with language plugin and dialect identifiers.
4. Executable targets with ordered source-group references.
5. Disk targets with executable references and ordinary file lists.
6. Project source and build directory configuration.
7. A parser for project files.
8. A writer that preserves declaration order and comments.
9. Project file path handling.
10. Source and build path resolution.
11. ProjectExplorer integration through Qt Model/View.
12. Project-file editing through the integrated editor.
13. Project file reload and ProjectExplorer refresh after saving the project file.

The project file is the persistent representation. The `Project` model is the authoritative in-memory representation while a project is open.

## 3. Project file format

The project file format is defined separately.

The following document is the authoritative specification and must be followed by all Project System components:

[Project File Format](../architecture/PROJECT-FILE-FORMAT.md)

The format uses the declaration names:

- `project()`
- `source()`
- `executable()`
- `disk()`
- `run()`

The format does not use an `add_` prefix.

## 4. Architecture

The Project area is independent of Qt Widgets and the GUI.

The project model is the single authoritative in-memory representation of an opened project.

The ProjectExplorer is a view and editing interface for this model. It must not maintain a second copy of the project data.

The GUI integration uses Qt Model/View architecture:

- `Project` provides the actual project data.
- `ProjectExplorerModel` adapts the project data to `QAbstractItemModel`.
- `ProjectExplorer` displays the model and provides context-menu operations.

Changes made through the ProjectExplorer are applied to the project model through defined operations.

### Language and dialect information

Each source group defines a language plugin and a dialect supported by that plugin.

The project model stores both identifiers separately.

For the current BASIC plugin:

- Plugin ID: `BASIC`
- Dialect IDs: `V2` and `HARE`

The project model does not load or verify installed language plugins. Plugin discovery, availability and dialect compatibility are responsibilities of the Language system and the language plugin.

### Executable compatibility

An executable may reference multiple source groups and multiple dialects.

All source groups referenced by one executable must belong to the same language plugin. Different dialects of that plugin are allowed.

The language plugin is responsible for the complete language-specific build process.

## 5. Project model

| Component | Responsibility |
|---|---|
| `Project` | Central project data, directories, declarations and lifecycle |
| `ProjectSource` | Source group, language plugin, dialect, directory and ordered file list |
| `ProjectExecutable` | Executable target, output, processing options and ordered source references |
| `ProjectDisk` | Disk target, output, executable references and ordinary files |
| `ProjectRun` | Named Run configuration and ordered Run operations |
| `ProjectRunStep` | One operation in a Run configuration |
| `ProjectDeclaration` | Declaration type, name and project-file ordering |
| `ProjectParser` | Read project file and construct project model |
| `ProjectWriter` | Serialize project model and preserve comments |

The Project model does not depend on Qt Widgets or on the Language plugin system.

It does not perform builds or execute Run configurations.

## 6. Directories and paths

The project directory is the directory containing the `.c64prj` file.

The project model provides path resolution for:

- Source root directory
- Source-group directory
- Individual source files
- Build directory
- Build output files

`SOURCE_DIR` and `BUILD_DIR` are relative to the project directory.

All build results are written below `BUILD_DIR`.

There is no separate `OUTPUT_DIR` in the current project format.

A future output directory may be introduced when Run operations need to produce persistent runtime artifacts such as printer output or other files.

## 7. Run configurations

A project may contain multiple named Run configurations.

Each Run configuration stores an ordered list of operations.

The initial supported operation is `LOAD_PRG`.

A `LOAD_PRG` operation references a PRG file directly and resolves it relative to `BUILD_DIR`.

Run configurations are independent of executable declarations. They do not assume that one executable corresponds to one particular Run configuration.

`DEFAULT_RUN` optionally selects the Run configuration used by the project-level Run command.

Before execution, the Run controller must validate all referenced files. If any file is missing or invalid, execution must be aborted before changing emulator state.

The Run controller owns emulator interaction. The Project model only stores the Run configuration.

The model is designed to allow future operation types without introducing a generic execution engine prematurely.

## 8. Build and Run responsibilities

The Project System stores project data. It does not implement language-specific build behavior.

Each language plugin owns its complete Build implementation, including source resolution, processing, syntax checking and compilation.

The general Build controller selects the executable and invokes the corresponding language plugin.

The Run controller is separate from the Build controller.

Build and Run are distinct actions. Running a configuration does not automatically trigger a Build.

## 9. ProjectExplorer

The ProjectExplorer displays the project model through the Qt Model/View architecture.

It provides context-menu operations for project elements.

The ProjectExplorer must reflect changes in the project model and must not become an independent source of project data.

Run configurations are represented as project nodes and can be executed individually.

The project-level Run action uses `DEFAULT_RUN`.

## 10. Project file editing

The project file can be opened from the Project context menu in an editor tab.

When the project file is saved:

1. The file is written.
2. The project file is parsed again.
3. If parsing succeeds, the in-memory project model is replaced.
4. The ProjectExplorer is refreshed.
5. If parsing fails, the previous project model remains active and the error is reported.

This prevents an invalid project file from partially replacing the active project model.

## 11. Current implementation sequence

The Project foundation is implemented.

The remaining Run extension is implemented in these stages:

1. Add Run data structures to the Project model.
2. Extend the parser and writer for `run()` and `DEFAULT_RUN`.
3. Update the BasASM64 example project.
4. Add Run nodes to ProjectExplorer.
5. Add Run context-menu actions.
6. Implement `ProjectRunController`.
7. Connect the controller to the emulator while keeping MainWindow slim.
8. Validate Run configurations with real PRG files.

The Run controller must use the existing emulator controller interface and must not access emulator worker internals directly.

## 12. Acceptance criteria

The Project System foundation is considered implemented when:

- Project files can be parsed into a complete project model.
- The project model preserves declaration and list ordering.
- Source groups store language plugin and dialect identifiers separately.
- Executables can reference multiple source groups and dialects from the same plugin.
- Invalid project files produce useful parser errors.
- Structural reference errors are detected.
- Comments survive loading and saving according to the project format specification.
- The writer produces valid project files.
- ProjectExplorer displays the project model without duplicating project data.
- Project changes through ProjectExplorer update the project model.
- Project files can be opened and saved through the application.
- Saving a project file refreshes ProjectExplorer after successful parsing.
- The Project area remains independent of Qt Widgets and the Language plugin system.

Run extension acceptance additionally requires:

- Multiple named Run configurations are supported.
- `DEFAULT_RUN` is validated and persisted.
- Run operations preserve their declared order.
- `LOAD_PRG` resolves files relative to `BUILD_DIR`.
- All referenced files are validated before emulator state changes.
- The Run controller performs emulator interaction independently of MainWindow.

