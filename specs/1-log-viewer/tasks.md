# Tasks: Log Viewer with MVP Architecture

**Input**: Design documents from `/specs/1-log-viewer/`
**Prerequisites**: plan.md (required), spec.md (required for user stories), research.md, data-model.md, contracts/
**Tests**: Tests are OPTIONAL based on spec requirements (not explicitly requested in spec).
**Organization**: Tasks are grouped by user story to enable independent implementation and testing of each story.

## Format: `[ID] [P?] [Story?] Description`

- **[P]**: Can run in parallel (different files, no dependencies)
- **[Story]**: Which user story this task belongs to (e.g., US1, US2, US3)
- Include exact file paths in descriptions

## Path Conventions

- **Single project**: `src/`, `tests/` at repository root
- Paths shown below assume single project - adjust based on plan.md structure

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Project initialization and basic structure

**Note**: Tests are NOT included in this phase based on spec requirements (tests not explicitly requested).

- [ ] T001 Create project structure per implementation plan
- [ ] T002 Initialize C++20 project with CMake and Qt 6.10
- [ ] T003 [P] Configure CMake with C++20 standard and Qt 6.10
- [ ] T004 [P] Configure Qt Creator workspace settings

**Checkpoint**: Foundation ready - user story implementation can begin

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Core infrastructure that MUST be complete before ANY user story can be implemented

**Note**: Tests are NOT included in this phase based on spec requirements.

**⚠️ CRITICAL**: No user story work can begin until this phase is complete

Examples of foundational tasks (adjust based on your project):

- [ ] T005 Setup LogModel base class (Observer pattern Subject)
- [ ] T006 [P] Setup LogTableView base class (QWidget, Observer pattern)
- [ ] T007 [P] Setup MainPresenter base class (Mediator pattern)
- [ ] T008 [P] Setup LogEntry data structure with Doxygen comments
- [ ] T009 [P] Setup LogFilterCriteria class (Strategy pattern)
- [ ] T010 [P] Setup ColorScheme class (Memento pattern)
- [ ] T011 [P] Setup WindowSettings class (Memento pattern)
- [ ] T012 [P] Setup ParsedLogData class (collection with metadata)
- [ ] T013 [P] Implement log file parser (ILogParser implementation)
- [ ] T014 [P] Implement Qt-based log parser for `[LEVEL]TIME[PID,TID] tag:TAG MESSAGE`
- [ ] T015 [P] Create QAbstractTableModel wrapper for LogModel
- [ ] T016 [P] Configure error handling (no exceptions, error codes)
- [ ] T017 [P] Setup settings persistence (QSettings with IniFormat)
- [ ] T018 [P] Implement utility classes (SettingsManager, RegexUtils)
- [ ] T019 [P] Setup Google Test framework integration
- [ ] T020 [P] Create CMakeLists.txt with project structure

**Checkpoint**: Foundation ready - user story implementation can now begin in parallel

---

## Phase 3: User Story 1 - Basic Log File Viewing (Priority: P1) 🎯 MVP

**Goal**: Implement basic log file loading and display with 6-column table.

**Independent Test**: Can be fully tested by opening a 5MB log file and verifying it loads and displays in a table with proper column formatting within performance requirement of 3 seconds.

**Design Patterns Applied**: Observer (Model notifies Presenter), Composite (View components), Mediator (Presenter coordinates)

### Implementation for User Story 1

- [ ] T021 [US1] Implement LogModel class with Observer pattern signals
- [ ] T022 [US1] Implement LogModel::loadFile() with chunked loading strategy
- [ ] T023 [US1] Implement LogModel lazy loading with canFetchMore()/fetchMore()
- [ ] T024 [US1] Implement LogModel data access (entryCount, entryAt, applyFilter)
- [ ] T025 [US1] Implement MainPresenter class with Mediator pattern
- [ ] T026 [US1] Implement MainPresenter::initialize() connecting Model and View
- [ ] T027 [US1] Implement MainPresenter::openFile() handling file open requests
- [ ] T028 [US1] Implement MainPresenter fileLoaded error handling
- [ ] T029 [US1] Implement LogTableView QWidget with 6 columns
- [ ] T030 [US1] Implement LogTableView::setModel() to display LogModel data
- [ ] T031 [US1] Implement LogTableView applyColorScheme() for level colors
- [ ] T032 [US1] Implement LogTableView updateRowHighlight() for regex matches
- [ ] T033 [US1] Implement ToolbarView QWidget with file open button
- [ ] T034 [US1] Implement ToolbarView::updateLevels() from detected levels
- [ ] T035 [US1] Implement StatusView for loading progress and entry count
- [ ] T036 [US1] Implement MainView QWidget combining all View components
- [ ] T037 [US1] Implement MainView signal/slot connections to Presenter
- [ ] T038 [US1] Implement MainView::updateData() slot from Presenter
- [ ] T039 [US1] Implement MainView::showError() slot for error dialogs
- [ ] T040 [US1] Implement MainView::showLoadingProgress() slot for file load progress
- [ ] T041 [US1] Implement MainView::hideLoadingProgress() slot when load complete
- [ ] T042 [US1] Implement main.cpp application entry point
- [ ] T043 [US1] Configure high DPI scaling (Qt 6 automatic)
- [ ] T044 [US1] Add window geometry defaults (80% screen, 50% minimum)
- [ ] T045 [US1] Implement settings persistence (window state, column widths)

**Checkpoint**: At this point, User Story 1 should be fully functional and testable independently

---

## Phase 4: User Story 2 - Log Level and Tag Filtering (Priority: P1)

**Goal**: Implement real-time level and tag filtering with immediate response.

**Independent Test**: Can be tested by loading a log file with multiple levels and tags, then applying filters to verify only matching entries display with immediate response within 500ms.

**Design Patterns Applied**: Strategy (filter algorithms), Composite (multi-condition filters)

### Implementation for User Story 2

- [ ] T046 [US2] Implement LevelFilterStrategy class (Strategy pattern)
- [ ] T047 [US2] Implement TagFilterStrategy class (Strategy pattern)
- [ ] T048 [US2] Implement CompositeFilter class (Composite pattern for AND/OR logic)
- [ ] T049 [US2] Implement FilterPresenter class coordinating FilterDialog and settings
- [ ] T050 [US2] Implement FilterDialog QWidget for filter settings
- [ ] T051 [US2] Implement LevelFilterComboBox custom widget with checkboxes
- [ ] T052 [US2] Implement TagFilterComboBox custom widget with checkboxes
- [ ] T053 [US2] Extend MainPresenter with filtering coordination logic
- [ ] T054 [US2] Extend MainPresenter::onLevelFilterChanged() handling level changes
- [ ] T055 [US2] Extend MainPresenter::onTagFilterChanged() handling tag changes
- [ ] T056 [US2] Extend LogModel::detectedLevels() to extract levels from file
- [ ] T057 [US2] Extend LogModel::detectedTags() to extract tags from file
- [ ] T058 [US2] Extend LogModel::applyFilter() with CompositeFilter
- [ ] T059 [US2] Extend ToolbarView with level and tag filter widgets
- [ ] T060 [US2] Connect ToolbarView filter signals to MainPresenter
- [ ] T061 [US2] Extend MainView with filter controls integration
- [ ] T062 [US2] Implement real-time filter application (immediate <500ms response)
- [ ] T063 [US2] Add filter status display (showing match count)

**Checkpoint**: At this point, User Stories 1 AND 2 should both work independently

---

## Phase 5: User Story 3 - Regular Expression Search and Highlighting (Priority: P2)

**Goal**: Implement PCRE regex search with text highlighting and color customization.

**Independent Test**: Can be tested by loading a log file, entering a regular expression, clicking filter, and verifying matching entries display with highlighted text within 500ms.

**Design Patterns Applied**: Strategy (search algorithms), Command (search operations), Decorator (text highlighting)

### Implementation for User Story 3

- [ ] T064 [US3] Implement RegexSearchStrategy class (Strategy pattern)
- [ ] T065 [US3] Implement SearchCommand class (Command pattern)
- [ ] T066 [US3] Implement RegexUtils for PCRE pattern validation and matching
- [ ] T067 [US3] Extend LogFilterCriteria with regex pattern support
- [ ] T068 [US3] Extend MainPresenter with search coordination logic
- [ ] T069 [US3] Extend MainPresenter::onRegexFilterRequested() handling regex requests
- [ ] T070 [US3] Extend LogModel filtering with regex strategy
- [ ] T071 [US3] Implement regex input field in ToolbarView
- [ ] T072 [US3] Implement regex filter button in ToolbarView
- [ ] T073 [US3] Extend ColorScheme with regex highlight color
- [ ] T074 [US3] Extend MainView with regex input controls
- [ ] T075 [US3] Connect regex signals to MainPresenter
- [ ] T076 [US3] Implement invalid regex error handling (FR-020)
- [ ] T077 [US3] Implement regex highlighting in LogTableView
- [ ] T078 [US3] Extend LogModel::updateRowHighlight() to include regex matches
- [ ] T079 [US3] Add text highlighting data to LogEntry or separate structure
- [ ] T080 [US3] Implement regex match search within ≤500ms (performance requirement)

**Checkpoint**: User Stories 1, 2, AND 3 should now all work with search functionality

---

## Phase 6: User Story 4 - Table Interaction and Data Export (Priority: P2)

**Goal**: Implement table sorting, multi-selection, and clipboard copy functionality.

**Independent Test**: Can be tested by performing multiple row selections, copying to clipboard, and verifying copied format matches original log format.

**Design Patterns Applied**: None (Qt native functionality)

### Implementation for User Story 4

- [ ] T081 [US4] Implement LogTableView column sorting (QSortFilterProxyModel)
- [ ] T082 [US4] Implement LogTableView column header click handling
- [ ] T083 [US4] Extend MainPresenter::onSortRequested() handling sort requests
- [ ] T084 [US4] Implement LogTableView multi-selection (Ctrl+click, Shift+click)
- [ ] T085 [US4] Implement LogTableView selection model tracking
- [ ] T086 [US4] Extend MainPresenter::onRowSelected() handling row selection
- [ ] T087 [US4] Extend MainPresenter::getSelectedTextForCopy() for clipboard
- [ ] T088 [US4] Implement clipboard copy functionality (FR-017)
- [ ] T089 [US4] Implement LogTableView column width adjustment by dragging
- [ ] T090 [US4] Extend MainView with sort controls (ascending/descending)
- [ ] T091 [US4] Implement context menu for "Copy" option (FR-018)
- [ ] T092 [US4] Connect context menu signals to MainPresenter

**Checkpoint**: User Stories 1, 2, 3, AND 4 should now all work with table interaction

---

## Phase 7: User Story 5 - Display Customization and Window Management (Priority: P3)

**Goal**: Implement color schemes, themes, and window state persistence.

**Independent Test**: Can be tested by changing color schemes, resizing windows, and verifying settings persist between sessions.

**Design Patterns Applied**: Memento (window state), Observer (theme changes)

### Implementation for User Story 5

- [ ] T093 [US5] Implement FilterDialog for color scheme settings
- [ ] T094 [US5] Implement color picker widgets (QColorDialog)
- [ ] T095 [US5] Extend FilterPresenter for dialog coordination
- [ ] T096 [US5] Extend FilterPresenter::onColorSchemeChanged() handling scheme changes
- [ ] T097 [US5] Extend MainPresenter with settings dialog handling
- [ ] T098 [US5] Extend MainPresenter::onDisplaySettingsRequested() opening dialog
- [ ] T099 [US5] Implement dark/light theme switching (Observer pattern)
- [ ] T100 [US5] Implement theme CSS files (dark.qss, light.qss)
- [ ] T101 [US5] Extend ToolbarView with display settings button
- [ ] T102 [US5] Connect display settings signals to MainPresenter
- [ ] T103 [US5] Implement window geometry save on close (FR-023)
- [ ] T104 [US5] Implement window geometry restore on startup
- [ ] T105 [US5] Implement column state persistence (widths, visibility, sort order)
- [ ] T106 [US5] Extend SettingsManager with color scheme persistence
- [ ] T107 [US5] Extend MainView::applyColorScheme() for theme application
- [ ] T108 [US5] Implement DPI-aware layout scaling
- [ ] T109 [US5] Add high-DPI icon resources (@2x naming convention)

**Checkpoint**: All user stories (1-5) should now be complete with customization features

---

## Phase 8: Polish & Cross-Cutting Concerns

**Purpose**: Improvements that affect multiple user stories

- [ ] T110 [P] Update Doxygen comments for all classes (pattern roles)
- [ ] T111 [P] Add PlantUML diagrams for design patterns in code comments
- [ ] T112 [P] Write design pattern documentation (Intent, Motivation, Structure, Participants)
- [ ] T113 [P] Create Architecture Decision Records (ADRs) for key decisions
- [ ] T114 [P] Performance optimization and profiling
- [ ] T115 [P] Memory leak detection and fixes
- [ ] T116 [P] Error handling improvements and user feedback
- [ ] T117 [P] Add keyboard shortcuts and accessibility features
- [ ] T118 [P] Code cleanup and refactoring following Google C++ Style Guide
- [ ] T119 [P] Update README.md with build instructions and usage

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No dependencies - can start immediately
- **Foundational (Phase 2)**: Depends on Setup completion - BLOCKS all user stories
- **User Stories (Phases 3-7)**: All depend on Foundational phase completion
  - User Story 1 (Phase 3) → Depends on T001-T020, T025-T045
  - User Story 2 (Phase 4) → Depends on T046-T063
  - User Story 3 (Phase 5) → Depends on T021, T064, T025
  - User Story 4 (Phase 6) → Depends on T029, T081, T025
  - User Story 5 (Phase 7) → Depends on T093, T025, T029

### User Story Dependencies

- **User Story 1 (P1)**: Depends on T001-T020, T025-T045
- **User Story 2 (P1)**: Depends on T025, T046-T063
- **User Story 3 (P2)**: Depends on T025, T064, T069, T027
- **User Story 4 (P2)**: Depends on T025, T029, T081, T088
- **User Story 5 (P3)**: Depends on T025, T093, T097, T027

### Within Each User Story

- **Setup (Phase 1)**: No dependencies - all [P] tasks can run in parallel
- **Foundational (Phase 2)**: All tasks must complete sequentially (no [P] markers)
- **User Story phases**: Tests before implementation, Models before Views/Presenter
- **Models first**: LogModel implementation before Presenter logic
- **Views second**: View implementation before MainView assembly
- **Presenter last**: MainPresenter assembly to connect Model and View

### Parallel Opportunities

- **Phase 1 (Setup)**: All [P] tasks (T002-T004) can run in parallel
- **User Story 1 Models**: T005-T014 can run in parallel
- **User Story 1 Views**: T029-T041 can run in parallel
- **User Story 2**: T046-T063 can run in parallel after T025 complete
- **User Story 3**: T064-T080 can run in parallel after T025 complete
- **User Story 4**: T081-T092 can run in parallel after T025 complete
- **User Story 5**: T093-T109 can run in parallel after T025 complete

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1: Setup (T001-T004)
2. Complete Phase 2: Foundational (T005-T020)
3. Complete Phase 3: User Story 1 (T021-T045)
4. **STOP and VALIDATE**: Test User Story 1 independently
5. Deploy/demo if ready

### Incremental Delivery

1. Complete Setup + Foundational → Foundation ready
2. Add User Story 1 → Test independently → Deploy/Demo (MVP!)
3. Add User Story 2 → Test independently → Deploy/Demo
4. Add User Story 3 → Test independently → Deploy/Demo
5. Add User Story 4 → Test independently → Deploy/Demo
6. Add User Story 5 → Test independently → Deploy/Demo
7. Each story adds value without breaking previous stories

### Parallel Team Strategy

With multiple developers:

1. Team completes Setup + Foundational together
2. Once Foundational is done:
   - Developer A: User Story 1
   - Developer B: User Story 2
   - Developer C: User Story 3
3. Stories complete and integrate independently
4. Final Phase 8: Polish together

---

## Notes

- [P] tasks = different files, no dependencies (can run in parallel)
- [Story] label maps task to specific user story (US1-US5)
- Tests are NOT included (not explicitly requested in spec)
- Each task has clear file path and implementation details
- Complete all tasks in a phase before moving to next phase
- Stop at any checkpoint to validate story independently
- MVP delivery: Complete Phases 1, 2, and 3 for minimum viable product
- Commit after each task or logical group using `[Pattern] Description` format per constitution
