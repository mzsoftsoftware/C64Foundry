# Work Package: Project System

**Status:** Planned  
**Priority:** Current  
**Related:** [C64Foundry Architecture](../architecture/ARCHITECTURE.md)  
**Project format:** [Project File Format](../architecture/PROJECT-FILE-FORMAT.md)

## 1. Goal

Introduce a project system that turns C64Foundry into an integrated C64 development environment.

The project system manages source files, executable PRG targets and D64 disk images. It provides the foundation for the integrated editor, compiler, build system and ProjectExplorer.

The initial implementation focuses on simple BASIC V2 projects. The architecture must allow later extensions without requiring a redesign.

## 2. Scope

### Included

1. Establish the project file format.
2. Implement the in-memory project model.
3. Implement a parser that reads project files and constructs the model.
4. Implement a writer that saves the model while preserving comments.
5. Provide the project data through a Qt Model/View adapter for the ProjectExplorer.
6. Support project editing through the ProjectExplorer.
7. Integrate the Project area into the existing CMake application target.
8. Integrate project open, save and recent-project handling.

### Excluded from the initial implementation

- BASIC compiler and tokenizer
- BASIC syntax highlighting and syntax checking
- Build system and build configurations
- Source preprocessing and replacements
- D64 image creation and modification
- Runtime loading of HARE-BASIC
- Project dependencies
- Advanced project properties

These features will use the project model in later work packages.

## 3. Project file format

The project file format is defined separately.

The following document is the authoritative specification and must be followed by all Project System components:

[Project File Format](../architecture/PROJECT-FILE-FORMAT.md)

The Work Package does not duplicate format syntax or parsing rules.

## 4. Architecture

The Project area is independent of Qt Widgets and the GUI.

The project model is the single authoritative in-memory representation of an opened project.

The ProjectExplorer is a view and editing interface for this model. It must not maintain a second copy of the project data.

The GUI integration uses Qt Model/View architecture:

- `Project` provides the actual project data.
- `ProjectExplorerModel` adapts the project data to `QAbstractItemModel`.
- `QTreeView` displays the model.

The ProjectExplorer model is an adapter and does not own a separate project data structure.

Changes made through the ProjectExplorer are applied to the project model through defined operations.

## 5. Components

| Component | Responsibility |
|---|---|
| `Project` | Central project data and lifecycle |
| `ProjectSource` | Source group, dialect and ordered file list |
| `ProjectExecutable` | Executable target, output and source references |
| `ProjectDisk` | Disk target, output, executable references and ordinary files |
| `ProjectParser` | Read project file and construct project model |
| `ProjectWriter` | Serialize project model and preserve comments |
| `ProjectExplorerModel` | Qt Model/View adapter |

The exact class interfaces and ownership details are established during implementation.

## 6. ProjectExplorer

The ProjectExplorer is both a project view and an editing interface.

Supported operations are intended to include:

- Add, remove and rename source groups.
- Add, remove, rename and reorder source files.
- Add, remove and rename executables.
- Add and remove source references from executables.
- Add, remove and rename disks.
- Add and remove executable references on disks.
- Add, remove and rename ordinary disk files.
- Reorder project elements where ordering is meaningful.
- Drag & Drop for moving and linking project elements.

Context menus provide the primary editing commands. Drag & Drop provides additional interaction.

Moving a source file and linking a source group to an executable are distinct operations. A source group may be referenced by multiple executables.

The ProjectExplorer must reflect changes in the project model and must not become an independent source of project data.

## 7. Implementation sequence

1. Create the Project directory and core data structures.
2. Implement the project model and declaration ordering.
3. Implement the parser, including syntax and reference checks.
4. Implement comment storage and the writer.
5. Verify reading and writing with representative project files.
6. Add the ProjectExplorer Qt model.
7. Connect the model to the existing ProjectExplorer widget.
8. Implement context-menu operations.
9. Implement Drag & Drop operations.
10. Integrate project open, save and recent-project handling.

The Project Core must be usable independently of the GUI before ProjectExplorer integration begins.

## 8. Acceptance criteria

- Project files can be parsed into a complete project model.
- The project model preserves declaration and list ordering.
- Source groups, executables and disks are represented correctly.
- Invalid project files produce useful parser errors.
- Comments survive loading and saving according to the project format specification.
- The writer produces valid project files.
- The ProjectExplorer displays the project model without duplicating project data.
- Project changes through the ProjectExplorer update the project model.
- Project files can be opened and saved through the application.
- The Project area remains independent of Qt Widgets.

## 9. Completion

This Work Package is complete when all acceptance criteria have been met and the Project System is integrated into the application.

Further compiler, build-system and disk-image functionality will be handled in separate work packages.

