# Tasks: Log Viewer with MVP Architecture

**Input**: Design documents from `/specs/1-log-viewer/`
**Prerequisites**: plan.md (required), spec.md (required for user stories), research.md, data-model.md, contracts/

**Tests**: Tests are NOT included in this task list. The feature specification does not explicitly request test tasks, so implementation tasks only.

**Organization**: Tasks are grouped by user story to enable independent implementation and testing of each story.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies)
- **[Story]**: Which user story this task belongs to (e.g., US1, US2, US3)
- Include exact file paths in descriptions

## Path Conventions

- **Single project**: `src/`, `tests/` at repository root
- Paths shown below assume single project structure from plan.md

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Project initialization and basic structure

- [ ] T001 Create project directory structure per implementation plan (src/, tests/, docs/, resources/)
- [ ] T002 Initialize CMakeLists.txt for C++20 Qt 6.10 project with required modules (Widgets, Core, Gui)
- [ ] T003 [P] Configure Qt 6.10 High DPI scaling in src/main.cpp
- [ ] T004 [P] Create Google C++ Style Guide configuration (.clang-format or similar)
- [ ] T005 Create README.md with project description and build instructions

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Core infrastructure that MUST be complete before ANY user story can be implemented

**⚠️ CRITICAL**: No user story work can begin until this phase is complete

- [ ] T006 Create LogEntry struct in src/models/LogEntry.h with fields (line_number, level, timestamp, process_id, thread_id, tag, content, raw_line)
- [ ] T007 [P] Create LogEntry struct implementation in src/models/LogEntry.cpp with constructor
- [ ] T008 Create HighlightMatch struct in src/models/LogEntry.h with start_pos, end_pos, color fields
- [ ] T009 Create LogFilterCriteria class in src/models/LogFilterCriteria.h with level/tag/regex filters and AND logic
- [ ] T010 [P] Implement LogFilterCriteria class in src/models/LogFilterCriteria.cpp with validation and matching logic
- [ ] T011 Create ColorScheme class in src/models/ColorScheme.h with default level colors and UI colors
- [ ] T012 [P] Implement ColorScheme class in src/models/ColorScheme.cpp with serialization (QSettings) and reset to defaults
- [ ] T013 Create WindowSettings class in src/models/WindowSettings.h with geometry and column configurations
- [ ] T014 [P] Implement WindowSettings class in src/models/WindowSettings.cpp with serialization for QSettings
- [ ] T015 Create ParsedLogData class in src/models/ParsedLogData.h as QObject with signals (dataChanged, filterApplied, fileLoaded, loadingProgress)
- [ ] T016 [P] Implement ParsedLogData class in src/models/ParsedLogData.cpp with entry management, filtering, and metadata
- [ ] T017 Create ILogModel interface in src/models/ILogModel.h with data access, filtering, and file operations
- [ ] T018 Create ILogParser interface in src/models/ILogParser.h with parseLine and isValidFormat methods
- [ ] T019 Create IFilterStrategy interface in src/models/IFilterStrategy.h with matches method
- [ ] T020 Create IColorSchemeProvider interface in src/models/IColorSchemeProvider.h with color access methods
- [ ] T021 Create ISettingsPersistence interface in src/models/ISettingsPersistence.h with save/load methods
- [ ] T022 Create IMainPresenter interface in src/presenters/IMainPresenter.h with coordination methods
- [ ] T023 Create IFilterPresenter interface in src/presenters/IFilterPresenter.h with dialog coordination methods
- [ ] T024 Create IMainView interface in src/views/IMainView.h with toolbar, table, status update methods
- [ ] T025 Create ILogTableView interface in src/views/ILogTableView.h with display and selection methods
- [ ] T026 Create IToolbarView interface in src/views/IToolbarView.h with filter and control methods
- [ ] T027 Create IStatusView interface in src/views/IStatusView.h with status and progress methods
- [ ] T028 Create IFilterDialog interface in src/views/IFilterDialog.h with color scheme editing methods
- [ ] T029 Create LogModel class in src/models/LogModel.h subclassing QAbstractTableModel and ILogModel (Observer pattern: Subject)
- [ ] T030 [P] Implement LogModel class in src/models/LogModel.cpp with lazy loading, filtering, and Qt Model/View pattern
- [ ] T031 Create LogParser class in src/utils/LogParser.h implementing ILogParser for format `[LEVEL]TIME[PID,TID] tag:TAG MESSAGE`
- [ ] T032 [P] Implement LogParser class in src/utils/LogParser.cpp with regex-based parsing and UTF-8 support
- [ ] T033 Create RegexUtils class in src/utils/RegexUtils.h with QRegularExpression helper methods
- [ ] T034 [P] Implement RegexUtils class in src/utils/RegexUtils.cpp with PCRE validation and matching
- [ ] T035 Create SettingsManager class in src/utils/SettingsManager.h implementing ISettingsPersistence
- [ ] T036 [P] Implement SettingsManager class in src/utils/SettingsManager.cpp with QSettings (IniFormat) for cross-platform persistence
- [ ] T037 Create MainPresenter class in src/presenters/MainPresenter.h implementing IMainPresenter (Mediator pattern: Mediator)
- [ ] T038 [P] Implement MainPresenter class in src/presenters/MainPresenter.cpp with Model-View coordination and business logic
- [ ] T039 Create FilterPresenter class in src/presenters/FilterPresenter.h implementing IFilterPresenter (Mediator pattern: Mediator)
- [ ] T040 [P] Implement FilterPresenter class in src/presenters/FilterPresenter.cpp with dialog coordination
- [ ] T041 Create MainView class in src/views/MainView.h subclassing QWidget and IMainView (Observer pattern: Observer)
- [ ] T042 [P] Implement MainView class in src/views/MainView.cpp with toolbar, table, status bar layout (Composite pattern: Composite)
- [ ] T043 Create LogTableView class in src/views/LogTableView.h subclassing QWidget and ILogTableView (Composite pattern: Leaf)
- [ ] T044 [P] Implement LogTableView class in src/views/LogTableView.cpp with QTableView and custom delegate for highlighting
- [ ] T045 Create ToolbarView class in src/views/ToolbarView.h subclassing QWidget and IToolbarView (Composite pattern: Leaf)
- [ ] T046 [P] Implement ToolbarView class in src/views/ToolbarView.cpp with open button, level/tag filters, regex input
- [ ] T047 Create StatusView class in src/views/StatusView.h subclassing QWidget and IStatusView (Composite pattern: Leaf)
- [ ] T048 [P] Implement StatusView class in src/views/StatusView.cpp with status message and progress bar
- [ ] T049 Create FilterDialog class in src/views/FilterDialog.h subclassing QDialog and IFilterDialog (Composite pattern: Leaf)
- [ ] T050 [P] Implement FilterDialog class in src/views/FilterDialog.cpp with color picker controls for level colors and regex highlight
- [ ] T051 Create LevelFilterComboBox custom widget in src/widgets/LevelFilterComboBox.h with checkbox dropdown
- [ ] T052 [P] Implement LevelFilterComboBox custom widget in src/widgets/LevelFilterComboBox.cpp with multi-select support
- [ ] T053 Create TagFilterComboBox custom widget in src/widgets/TagFilterComboBox.h with checkbox dropdown
- [ ] T054 [P] Implement TagFilterComboBox custom widget in src/widgets/TagFilterComboBox.cpp with multi-select support
- [ ] T055 Create SearchLineEdit custom widget in src/widgets/SearchLineEdit.h with regex validation
- [ ] T056 [P] Implement SearchLineEdit custom widget in src/widgets/SearchLineEdit.cpp with error indicator for invalid regex
- [ ] T057 Implement application entry point in src/main.cpp with QApplication, MainPresenter, and MainView initialization
- [ ] T058 Configure CMakeLists.txt to build all source files and link Qt 6.10 libraries

**Checkpoint**: Foundation ready - user story implementation can now begin in parallel

---

## Phase 3: User Story 1 - Basic Log File Viewing (Priority: P1) 🎯 MVP

**Goal**: Enable users to open and view log files in a structured table format with 6 columns (level, time, process ID, thread ID, tag, content)

**Independent Test**: Load a 5MB log file and verify it displays in a table within 3 seconds with proper column formatting

### Implementation for User Story 1

- [ ] T059 [US1] Implement file open dialog in MainPresenter::openFileDialog in src/presenters/MainPresenter.cpp using QFileDialog
- [ ] T060 [US1] Implement file loading in MainPresenter::openFile in src/presenters/MainPresenter.cpp with validation for .log extension
- [ ] T061 [US1] Implement file reading in LogModel::loadFile in src/models/LogModel.cpp using QFile with QTextStream and UTF-8 encoding
- [ ] T062 [US1] Implement log line parsing in LogParser::parseLine in src/utils/LogParser.cpp for format `[LEVEL]TIME[PID,TID] tag:TAG MESSAGE`
- [ ] T063 [US1] Implement lazy loading with canFetchMore and fetchMore in LogModel in src/models/LogModel.cpp for memory efficiency
- [ ] T064 [US1] Implement loading progress dialog in MainPresenter in src/presenters/MainPresenter.cpp with minimum 1-second update frequency
- [ ] T065 [US1] Connect Model signals to Presenter in MainPresenter::initialize in src/presenters/MainPresenter.cpp (Observer pattern)
- [ ] T066 [US1] Implement QAbstractTableModel overrides in LogModel in src/models/LogModel.cpp (rowCount, columnCount, data)
- [ ] T067 [US1] Implement table display update in MainView::updateData in src/views/MainView.cpp with 6-column layout
- [ ] T068 [US1] Implement toolbar UI in ToolbarView in src/views/ToolbarView.cpp with "Import Log File" button
- [ ] T069 [US1] Implement status bar updates in StatusView in src/views/StatusView.cpp showing entry count
- [ ] T070 [US1] Implement error handling for file read errors in MainPresenter in src/presenters/MainPresenter.cpp with error dialog
- [ ] T071 [US1] Implement malformed line handling in LogParser in src/utils/LogParser.cpp (skip invalid lines per spec FR-006)
- [ ] T072 [US1] Implement UTF-8 Chinese/English character display in LogModel in src/models/LogModel.cpp using QTextCodec or QString
- [ ] T073 [US1] Implement performance optimization for 5MB files in LogModel in src/models/LogModel.cpp (chunked loading, 3-second target)
- [ ] T074 [US1] Implement window title update in MainView::setWindowTitle in src/views/MainView.cpp showing loaded file name
- [ ] T075 [US1] Implement window geometry defaults (80% screen size, 50% minimum) in MainView in src/views/MainView.cpp

**Checkpoint**: At this point, User Story 1 should be fully functional and testable independently

---

## Phase 4: User Story 2 - Log Level and Tag Filtering (Priority: P1)

**Goal**: Enable users to filter log entries by level and tag with real-time updates within 500ms

**Independent Test**: Load a log file with multiple levels and tags, apply filters, and verify only matching entries display within 500ms

### Implementation for User Story 2

- [ ] T076 [US2] Implement level filter dropdown in LevelFilterComboBox in src/widgets/LevelFilterComboBox.cpp with checkbox multi-select
- [ ] T077 [US2] Implement tag filter dropdown in TagFilterComboBox in src/widgets/TagFilterComboBox.cpp with checkbox multi-select
- [ ] T078 [US2] Implement level detection in ParsedLogData in src/models/ParsedLogData.cpp (extract unique levels from file)
- [ ] T079 [US2] Implement tag detection in ParsedLogData in src/models/ParsedLogData.cpp (extract unique tags from file)
- [ ] T080 [US2] Implement filter criteria matching in LogFilterCriteria::matches in src/models/LogFilterCriteria.cpp with AND logic only
- [ ] T081 [US2] Implement filter application in LogModel::applyFilter in src/models/LogModel.cpp using filtered_indices
- [ ] T082 [US2] Implement filter performance optimization in LogModel in src/models/LogModel.cpp (cached lookups, ranges for 500ms target)
- [ ] T083 [US2] Connect level filter changes from View to Presenter in MainPresenter in src/presenters/MainPresenter.cpp
- [ ] T084 [US2] Connect tag filter changes from View to Presenter in MainPresenter in src/presenters/MainPresenter.cpp
- [ ] T085 [US2] Implement Presenter filter coordination in MainPresenter::onLevelFilterChanged in src/presenters/MainPresenter.cpp
- [ ] T086 [US2] Implement Presenter filter coordination in MainPresenter::onTagFilterChanged in src/presenters/MainPresenter.cpp
- [ ] T087 [US2] Implement real-time filter updates in MainView in src/views/MainView.cpp (update table as selections change)
- [ ] T088 [US2] Implement default show-all behavior in LogModel in src/models/LogModel.cpp (empty selection = show all)
- [ ] T089 [US2] Implement filter statistics display in StatusView in src/views/StatusView.cpp (show filtered count)
- [ ] T090 [US2] Update ToolbarView with level/tag filter UI in src/views/ToolbarView.cpp

**Checkpoint**: At this point, User Stories 1 AND 2 should both work independently

---

## Phase 5: User Story 3 - Regular Expression Search and Highlighting (Priority: P2)

**Goal**: Enable users to search log entries using PCRE regular expressions with matching text highlighting

**Independent Test**: Load a log file, enter a regular expression, apply filter, and verify matching entries display with highlighted text within 500ms

### Implementation for User Story 3

- [ ] T091 [US3] Implement regex input validation in SearchLineEdit in src/widgets/SearchLineEdit.cpp using QRegularExpression
- [ ] T092 [US3] Implement regex pattern matching in RegexUtils in src/utils/RegexUtils.cpp with PCRE syntax support
- [ ] T093 [US3] Implement regex filter criteria in LogFilterCriteria in src/models/LogFilterCriteria.cpp with case-sensitive option
- [ ] T094 [US3] Implement regex highlighting metadata in HighlightMatch in src/models/LogEntry.h with start_pos, end_pos, color
- [ ] T095 [US3] Implement regex matching in LogFilterCriteria::matches in src/models/LogFilterCriteria.cpp with highlight position tracking
- [ ] T096 [US3] Connect regex filter from View to Presenter in MainPresenter::onRegexFilterRequested in src/presenters/MainPresenter.cpp
- [ ] T097 [US3] Implement regex error handling in MainPresenter in src/presenters/MainPresenter.cpp (show error dialog on invalid regex)
- [ ] T098 [US3] Implement text highlighting delegate in LogTableView in src/views/LogTableView.cpp with custom QStyledItemDelegate
- [ ] T099 [US3] Implement highlight color from ColorScheme in LogTableView in src/views/LogTableView.cpp (apply regex_highlight_color)
- [ ] T100 [US3] Implement highlight update method in LogTableView::updateRowHighlight in src/views/LogTableView.cpp
- [ ] T101 [US3] Implement all-highlight update method in LogTableView::updateAllHighlights in src/views/LogTableView.cpp
- [ ] T102 [US3] Integrate regex filter with level/tag filters in LogModel::applyFilter in src/models/LogModel.cpp (AND logic only)
- [ ] T103 [US3] Update ToolbarView with regex input field in src/views/ToolbarView.cpp
- [ ] T104 [US3] Implement performance optimization for regex filtering in LogModel in src/models/LogModel.cpp (500ms target)

**Checkpoint**: All user stories 1, 2, and 3 should now be independently functional

---

## Phase 6: User Story 4 - Table Interaction and Data Export (Priority: P2)

**Goal**: Enable users to sort, select, and copy log entries with column resizing and context menu

**Independent Test**: Perform multiple row selections, sort by column, copy to clipboard, and verify copied format matches original log format

### Implementation for User Story 4

- [ ] T105 [US4] Implement column sorting in LogModel in src/models/LogModel.cpp with QSortFilterProxyModel or custom sorting
- [ ] T106 [US4] Connect sort requests from View to Presenter in MainPresenter::onSortRequested in src/presenters/MainPresenter.cpp
- [ ] T107 [US4] Implement sort toggle (ascending/descending) in LogTableView in src/views/LogTableView.cpp
- [ ] T108 [US4] Implement multi-row selection in LogTableView in src/views/LogTableView.cpp (Ctrl+click, Shift+click)
- [ ] T109 [US4] Implement selection signal in LogTableView::rowSelected in src/views/LogTableView.cpp
- [ ] T110 [US4] Connect selection to Presenter in MainPresenter::onRowSelected in src/presenters/MainPresenter.cpp
- [ ] T111 [US4] Implement copy to clipboard in MainPresenter::getSelectedTextForCopy in src/presenters/MainPresenter.cpp
- [ ] T112 [US4] Format copied text in original log format in MainPresenter in src/presenters/MainPresenter.cpp
- [ ] T113 [US4] Connect copy request from View to Presenter in MainPresenter in src/views/MainView.cpp (Ctrl+C shortcut)
- [ ] T114 [US4] Implement column resizing in LogTableView in src/views/LogTableView.cpp (drag borders)
- [ ] T115 [US4] Implement context menu in LogTableView in src/views/LogTableView.cpp (right-click menu)
- [ ] T116 [US4] Add "Copy" option to context menu in LogTableView in src/views/LogTableView.cpp
- [ ] T117 [US4] Implement column width persistence in WindowSettings in src/models/WindowSettings.cpp
- [ ] T118 [US4] Save column widths on resize in MainView in src/views/MainView.cpp via SettingsManager

**Checkpoint**: All user stories 1-4 should now be independently functional

---

## Phase 7: User Story 5 - Display Customization and Window Management (Priority: P3)

**Goal**: Enable users to customize colors and window layout with settings persistence across sessions

**Independent Test**: Change color schemes, resize windows, close and reopen application, verify settings persist

### Implementation for User Story 5

- [ ] T119 [US5] Implement display settings dialog in FilterDialog in src/views/FilterDialog.cpp with color picker controls
- [ ] T120 [US5] Implement color scheme editing in FilterDialog::setColorScheme in src/views/FilterDialog.cpp
- [ ] T121 [US5] Implement color scheme retrieval in FilterDialog::colorScheme in src/views/FilterDialog.cpp
- [ ] T122 [US5] Connect settings dialog to Presenter in MainPresenter::onDisplaySettingsRequested in src/presenters/MainPresenter.cpp
- [ ] T123 [US5] Implement color scheme change coordination in FilterPresenter in src/presenters/FilterPresenter.cpp
- [ ] T124 [US5] Apply color scheme to UI in MainView::applyColorScheme in src/views/MainView.cpp
- [ ] T125 [US5] Apply color scheme to table in LogTableView::applyColorScheme in src/views/LogTableView.cpp
- [ ] T126 [US5] Implement window geometry persistence in SettingsManager in src/utils/SettingsManager.cpp
- [ ] T127 [US5] Save window geometry on close in MainView in src/views/MainView.cpp (QSettings)
- [ ] T128 [US5] Restore window geometry on startup in MainView in src/views/MainView.cpp (QSettings)
- [ ] T129 [US5] Implement DPI-aware resizing in MainView in src/views/MainView.cpp (Qt 6 automatic scaling)
- [ ] T130 [US5] Implement minimum window size constraint (50% screen) in MainView in src/views/MainView.cpp
- [ ] T131 [US5] Implement splitter state persistence in WindowSettings in src/models/WindowSettings.cpp
- [ ] T132 [US5] Implement splitter resize handling in MainView in src/views/MainView.cpp
- [ ] T133 [US5] Load color scheme on startup in MainPresenter in src/presenters/MainPresenter.cpp (QSettings)
- [ ] T134 [US5] Do NOT persist filter criteria between sessions per spec FR-024 (use default on startup)

**Checkpoint**: All user stories should now be independently functional

---

## Phase 8: Polish & Cross-Cutting Concerns

**Purpose**: Improvements that affect multiple user stories

- [ ] T135 [P] Add Doxygen comments to all classes following template in src/models/, src/views/, src/presenters/ with @pattern and @role tags
- [ ] T136 [P] Create design pattern documentation in docs/patterns/ for Observer, Strategy, Composite, Mediator, Memento
- [ ] T137 [P] Create Architecture Decision Records in docs/adr/ for MVP architecture, Qt Table optimization, Regex library choice
- [ ] T138 Code cleanup and refactoring to ensure Google C++ Style Guide compliance
- [ ] T139 Performance optimization across all stories (validate 3s load, 500ms filter targets)
- [ ] T140 Add resource files (icons, themes) in resources/ with @2x high-DPI assets
- [ ] T141 Implement dark/light theme switching support in MainView in src/views/MainView.cpp
- [ ] T142 Create user documentation in README.md or docs/ with usage examples
- [ ] T143 Run quickstart.md validation (if exists) to verify end-to-end functionality
- [ ] T144 Verify memory usage ≤ 1.5x file size with profiling tools
- [ ] T145 Verify UI responsiveness ≤ 100ms with performance testing
- [ ] T146 Final code review and pattern validation (Observer, Strategy, Composite, Mediator, Memento)

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No dependencies - can start immediately
- **Foundational (Phase 2)**: Depends on Setup completion - BLOCKS all user stories
- **User Stories (Phase 3-7)**: All depend on Foundational phase completion
  - User stories can then proceed in parallel (if staffed)
  - Or sequentially in priority order (P1 → P2 → P3)
- **Polish (Phase 8)**: Depends on all desired user stories being complete

### User Story Dependencies

- **User Story 1 (P1)**: Can start after Foundational (Phase 2) - No dependencies on other stories
- **User Story 2 (P1)**: Can start after Foundational (Phase 2) - Integrates with US1 but independently testable
- **User Story 3 (P2)**: Can start after Foundational (Phase 2) - Integrates with US1/US2 but independently testable
- **User Story 4 (P2)**: Can start after Foundational (Phase 2) - Integrates with US1-3 but independently testable
- **User Story 5 (P3)**: Can start after Foundational (Phase 2) - Integrates with US1-4 but independently testable

### Within Each User Story

- Models before services/presenters
- Services/presenters before views
- Core implementation before integration
- Story complete before moving to next priority

### Parallel Opportunities

- All Setup tasks marked [P] can run in parallel (T003-T004)
- All Foundational tasks marked [P] can run in parallel within Phase 2 (T007, T010, T012, T014, T016, T018-T028, T030, T032, T034, T036, T038, T040, T042, T044, T046, T048, T050, T052, T054, T056)
- Once Foundational phase completes, all user stories can start in parallel (if team capacity allows)
- All Polish tasks marked [P] can run in parallel (T135, T136, T137)

---

## Parallel Example: User Story 1

```bash
# Launch core model tasks together:
Task: "Implement file reading in LogModel::loadFile in src/models/LogModel.cpp using QFile with QTextStream and UTF-8 encoding"
Task: "Implement log line parsing in LogParser::parseLine in src/utils/LogParser.cpp for format [LEVEL]TIME[PID,TID] tag:TAG MESSAGE"
Task: "Implement lazy loading with canFetchMore and fetchMore in LogModel in src/models/LogModel.cpp for memory efficiency"

# Launch UI tasks together:
Task: "Implement toolbar UI in ToolbarView in src/views/ToolbarView.cpp with Import Log File button"
Task: "Implement status bar updates in StatusView in src/views/StatusView.cpp showing entry count"
Task: "Implement table display update in MainView::updateData in src/views/MainView.cpp with 6-column layout"
```

---

## Parallel Example: User Story 2

```bash
# Launch filter UI tasks together:
Task: "Implement level filter dropdown in LevelFilterComboBox in src/widgets/LevelFilterComboBox.cpp with checkbox multi-select"
Task: "Implement tag filter dropdown in TagFilterComboBox in src/widgets/TagFilterComboBox.cpp with checkbox multi-select"

# Launch filter logic tasks together:
Task: "Implement level detection in ParsedLogData in src/models/ParsedLogData.cpp (extract unique levels from file)"
Task: "Implement tag detection in ParsedLogData in src/models/ParsedLogData.cpp (extract unique tags from file)"
Task: "Implement filter criteria matching in LogFilterCriteria::matches in src/models/LogFilterCriteria.cpp with AND logic only"
```

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1: Setup (T001-T005)
2. Complete Phase 2: Foundational (T006-T058) - CRITICAL blocks all stories
3. Complete Phase 3: User Story 1 (T059-T075)
4. **STOP and VALIDATE**: Test User Story 1 independently (load 5MB file, verify 3-second load)
5. Deploy/demo MVP

### Incremental Delivery

1. Complete Setup (Phase 1) + Foundational (Phase 2) → Foundation ready
2. Add User Story 1 (Phase 3) → Test independently → Deploy/Demo (MVP!)
3. Add User Story 2 (Phase 4) → Test independently → Deploy/Demo
4. Add User Story 3 (Phase 5) → Test independently → Deploy/Demo
5. Add User Story 4 (Phase 6) → Test independently → Deploy/Demo
6. Add User Story 5 (Phase 7) → Test independently → Deploy/Demo
7. Polish (Phase 8) → Final release
8. Each story adds value without breaking previous stories

### Parallel Team Strategy

With multiple developers:

1. Team completes Setup (Phase 1) + Foundational (Phase 2) together
2. Once Foundational is done:
   - Developer A: User Story 1 (Phase 3)
   - Developer B: User Story 2 (Phase 4)
   - Developer C: User Story 3 (Phase 5)
   - Developer D: User Story 4 (Phase 6)
3. Stories complete and integrate independently
4. Developer E: Polish (Phase 8) after all stories complete

---

## Notes

- [P] tasks = different files, no dependencies
- [Story] label maps task to specific user story for traceability
- Each user story should be independently completable and testable
- Commit after each task or logical group
- Stop at any checkpoint to validate story independently
- Avoid: vague tasks, same file conflicts, cross-story dependencies that break independence
- Tests are NOT included as the feature specification did not explicitly request them
- All tasks follow strict checklist format: `- [ ] [TaskID] [P?] [Story?] Description with file path`
- MVP scope: Phase 1 (Setup) + Phase 2 (Foundational) + Phase 3 (User Story 1)
- Performance targets: 5MB file load ≤ 3 seconds, filter response ≤ 500ms, UI response ≤ 100ms, memory ≤ 1.5x file size
- Design patterns applied: Observer (Model→Presenter), Strategy (Filter/Search), Composite (UI components), Mediator (Presenter), Memento (Settings)
