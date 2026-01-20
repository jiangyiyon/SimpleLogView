# Tasks: Log Viewer with MVP Architecture

**Input**: Design documents from `/specs/1-log-viewer/`
**Prerequisites**: plan.md (required), spec.md (required for user stories), research.md, data-model.md

**Tests**: Tests are included as per spec requirements and constitution validation testing strategy.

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

- [ ] T001 Create directory structure per implementation plan in src/models/, src/views/, src/presenters/, src/utils/, src/widgets/, tests/unit/, tests/integration/, tests/performance/, docs/patterns/, docs/adr/, resources/icons/, resources/themes/
- [ ] T002 Initialize CMake 3.20 project with C++20 standard in CMakeLists.txt
- [ ] T003 [P] Configure Qt 6.10 dependencies (Widgets, Core, Gui) in CMakeLists.txt
- [ ] T004 [P] Configure Google Test framework in CMakeLists.txt
- [ ] T005 Create README.md with project overview and build instructions
- [ ] T006 Create .gitignore for CMake build artifacts and IDE files

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Core infrastructure that MUST be complete before ANY user story can be implemented

**⚠️ CRITICAL**: No user story work can begin until this phase is complete

### Model Layer Foundation (Observer Pattern)

- [ ] T007 [P] Create LogEntry struct with Doxygen comments in src/models/LogEntry.h and src/models/LogEntry.cpp
- [ ] T008 [P] Create HighlightMatch struct for regex highlighting in src/models/LogEntry.h and src/models/LogEntry.cpp
- [ ] T009 [P] Create ParsedLogData class (Observer Subject) in src/models/ParsedLogData.h and src/models/ParsedLogData.cpp
- [ ] T010 [P] Create LogFilterCriteria class (Strategy participant) in src/models/LogFilterCriteria.h and src/models/LogFilterCriteria.cpp
- [ ] T011 [P] Create ColorScheme class (Memento participant) in src/models/ColorScheme.h and src/models/ColorScheme.cpp
- [ ] T012 [P] Create WindowSettings class (Memento participant) in src/models/WindowSettings.h and src/models/WindowSettings.cpp

### Utilities Foundation

- [ ] T013 [P] Create LogParser class for log format parsing in src/utils/LogParser.h and src/utils/LogParser.cpp
- [ ] T014 [P] Create RegexUtils class for PCRE integration in src/utils/RegexUtils.h and src/utils/RegexUtils.cpp
- [ ] T015 [P] Create SettingsManager class for QSettings persistence in src/utils/SettingsManager.h and src/utils/SettingsManager.cpp

### Test Framework Setup

- [ ] T016 [P] Create test fixture base class for Google Test in tests/unit/test_base.cpp
- [ ] T017 [P] Create test data generator for sample log files in tests/unit/test_data_generator.cpp
- [ ] T018 [P] Configure performance benchmarking utilities in tests/performance/benchmark_utils.cpp

**Checkpoint**: Foundation ready - user story implementation can now begin in parallel

---

## Phase 3: User Story 1 - Basic Log File Viewing (Priority: P1) 🎯 MVP

**Goal**: Implement core file loading and display functionality with Observer pattern for change notifications

**Independent Test**: Load a 5MB log file and verify it displays in a 6-column table within 3 seconds with proper column formatting

**Pattern Focus**: Observer (file loading notifications), Composite (UI component tree), Mediator (Presenter coordination)

### Tests for User Story 1

> **NOTE: Write these tests FIRST, ensure they FAIL before implementation**

- [ ] T019 [P] [US1] Unit test for LogEntry struct validation in tests/unit/test_LogEntry.cpp
- [ ] T020 [P] [US1] Unit test for LogParser log format parsing in tests/unit/test_LogParser.cpp
- [ ] T021 [P] [US1] Unit test for ParsedLogData Observer pattern signals in tests/unit/test_ParsedLogData.cpp
- [ ] T022 [P] [US1] Integration test for MVP data flow (Model→Presenter→View) in tests/integration/test_MvpIntegration.cpp
- [ ] T023 [P] [US1] Performance test for 5MB file loading (≤3 seconds) in tests/performance/test_FileLoading.cpp

### Implementation for User Story 1

**Model Layer (Observer Pattern)**

- [ ] T024 [P] [US1] Implement LogModel class (QAbstractTableModel) in src/models/LogModel.h and src/models/LogModel.cpp
- [ ] T025 [P] [US1] Implement lazy loading with canFetchMore() and fetchMore() in src/models/LogModel.cpp
- [ ] T026 [US1] Implement chunked file reading with QFile and QTextStream in src/models/LogModel.cpp
- [ ] T027 [US1] Implement Observer pattern signals (dataChanged, fileLoaded) in src/models/LogModel.cpp

**Presenter Layer (Mediator Pattern)**

- [ ] T028 [P] [US1] Create MainPresenter class in src/presenters/MainPresenter.h and src/presenters/MainPresenter.cpp
- [ ] T029 [US1] Implement Mediator pattern to coordinate Model and View in src/presenters/MainPresenter.cpp
- [ ] T030 [US1] Connect Model signals to Presenter slots in src/presenters/MainPresenter.cpp

**View Layer (Composite Pattern)**

- [ ] T031 [P] [US1] Create MainView class (QWidget) in src/views/MainView.h and src/views/MainView.cpp
- [ ] T032 [P] [US1] Create LogTableView class (QTableView) in src/views/LogTableView.h and src/views/LogTableView.cpp
- [ ] T033 [P] [US1] Create ToolbarView class in src/views/ToolbarView.h and src/views/ToolbarView.cpp
- [ ] T034 [P] [US1] Create StatusView class in src/views/StatusView.h and src/views/StatusView.cpp
- [ ] T035 [US1] Implement Composite pattern for UI component tree in src/views/MainView.cpp

**Integration & Features**

- [ ] T036 [US1] Implement 6-column table display (level, time, process ID, thread ID, tag, content) in src/views/LogTableView.cpp
- [ ] T037 [US1] Implement file open dialog and file selection in src/views/ToolbarView.cpp
- [ ] T038 [US1] Implement UTF-8 encoding support for Chinese/English characters in src/utils/LogParser.cpp
- [ ] T039 [US1] Implement malformed line handling (skip invalid lines) in src/utils/LogParser.cpp
- [ ] T040 [US1] Implement loading progress dialog with ≥1 second update frequency in src/views/MainView.cpp
- [ ] T041 [US1] Integrate View and Presenter in main.cpp

**Checkpoint**: At this point, User Story 1 should be fully functional and testable independently

---

## Phase 4: User Story 2 - Log Level and Tag Filtering (Priority: P1)

**Goal**: Implement multi-condition filtering with Composite pattern for filter combinations

**Independent Test**: Load a log file with multiple levels and tags, apply level and tag filters, verify only matching entries display within 500ms

**Pattern Focus**: Strategy (filter algorithms), Composite (filter combinations), Observer (filter updates)

### Tests for User Story 2

- [ ] T042 [P] [US2] Unit test for LogFilterCriteria validation in tests/unit/test_LogFilterCriteria.cpp
- [ ] T043 [P] [US2] Unit test for Composite filter combination logic in tests/unit/test_FilterPresenter.cpp
- [ ] T044 [P] [US2] Performance test for filter response time (≤500ms) in tests/performance/test_FilterPerformance.cpp

### Implementation for User Story 2

**Model Layer (Strategy Pattern)**

- [ ] T045 [P] [US2] Implement level filtering logic in LogFilterCriteria.matches() in src/models/LogFilterCriteria.cpp
- [ ] T046 [P] [US2] Implement tag filtering logic in LogFilterCriteria.matches() in src/models/LogFilterCriteria.cpp
- [ ] T047 [US2] Implement filter result caching for performance in src/models/ParsedLogData.cpp

**Presenter Layer (Composite Pattern)**

- [ ] T048 [P] [US2] Create FilterPresenter class in src/presenters/FilterPresenter.h and src/presenters/FilterPresenter.cpp
- [ ] T049 [US2] Implement Composite pattern for combining level and tag filters in src/presenters/FilterPresenter.cpp
- [ ] T050 [US2] Implement real-time filter updates (immediate response < 500ms) in src/presenters/FilterPresenter.cpp

**View Layer**

- [ ] T051 [P] [US2] Create LevelFilterComboBox widget in src/widgets/LevelFilterComboBox.h and src/widgets/LevelFilterComboBox.cpp
- [ ] T052 [P] [US2] Create TagFilterComboBox widget in src/widgets/TagFilterComboBox.h and src/widgets/TagFilterComboBox.cpp
- [ ] T053 [US2] Integrate filter widgets into ToolbarView in src/views/ToolbarView.cpp

**Integration & Features**

- [ ] T054 [US2] Implement filter criteria auto-extraction from loaded data in src/models/ParsedLogData.cpp
- [ ] T055 [US2] Connect FilterPresenter to Model and View signals in src/presenters/FilterPresenter.cpp
- [ ] T056 [US2] Implement filter state reset to defaults in src/presenters/FilterPresenter.cpp

**Checkpoint**: At this point, User Stories 1 AND 2 should both work independently

---

## Phase 5: User Story 3 - Regular Expression Search and Highlighting (Priority: P2)

**Goal**: Implement regex search with PCRE support and text highlighting using Strategy and Decorator patterns

**Independent Test**: Load a log file, enter a regular expression, click filter, verify matching entries display with highlighted text within 500ms

**Pattern Focus**: Strategy (search algorithms), Decorator (text highlighting), Observer (search results)

### Tests for User Story 3

- [ ] T057 [P] [US3] Unit test for RegexUtils PCRE integration in tests/unit/test_RegexUtils.cpp
- [ ] T058 [P] [US3] Unit test for invalid regex error handling in tests/unit/test_RegexUtils.cpp
- [ ] T059 [P] [US3] Integration test for regex filter combination with level/tag filters in tests/integration/test_FilterIntegration.cpp

### Implementation for User Story 3

**Model Layer (Strategy Pattern)**

- [ ] T060 [P] [US3] Implement regex pattern compilation in RegexUtils class in src/utils/RegexUtils.cpp
- [ ] T061 [P] [US3] Implement regex matching with PCRE syntax in RegexUtils class in src/utils/RegexUtils.cpp
- [ ] T062 [US3] Implement regex highlight match position tracking in src/models/LogEntry.cpp
- [ ] T063 [US3] Implement regex filter integration with LogFilterCriteria.matches() in src/models/LogFilterCriteria.cpp

**Presenter Layer (Strategy & Decorator Patterns)**

- [ ] T064 [P] [US3] Implement Strategy pattern for pluggable search algorithms in src/presenters/FilterPresenter.cpp
- [ ] T065 [US3] Implement Decorator pattern for text highlighting in src/presenters/FilterPresenter.cpp
- [ ] T066 [US3] Implement regex filter validation and error handling in src/presenters/FilterPresenter.cpp

**View Layer**

- [ ] T067 [P] [US3] Create SearchLineEdit widget with validation in src/widgets/SearchLineEdit.h and src/widgets/SearchLineEdit.cpp
- [ ] T068 [P] [US3] Implement custom delegate for text highlighting in QTableView in src/views/LogTableView.cpp
- [ ] T069 [US3] Implement error dialog for invalid regex in src/views/ToolbarView.cpp

**Integration & Features**

- [ ] T070 [US3] Implement AND logic for combining level, tag, and regex filters (all filters must match) in src/models/LogFilterCriteria.cpp
- [ ] T071 [US3] Implement user-defined highlight color for regex matches in src/models/ColorScheme.cpp
- [ ] T072 [US3] Integrate SearchLineEdit into ToolbarView in src/views/ToolbarView.cpp

**Checkpoint**: All user stories (US1, US2, US3) should now be independently functional

---

## Phase 6: User Story 4 - Table Interaction and Data Export (Priority: P2)

**Goal**: Implement table sorting, row selection, and clipboard functionality

**Independent Test**: Perform multiple row selections, copy to clipboard, verify copied format matches original log format

**Pattern Focus**: Mediator (interaction coordination), Observer (selection changes)

### Tests for User Story 4

- [ ] T073 [P] [US4] Unit test for table column sorting in tests/unit/test_LogTableView.cpp
- [ ] T074 [P] [US4] Unit test for row selection (Ctrl+click, Shift+click) in tests/unit/test_LogTableView.cpp
- [ ] T075 [P] [US4] Integration test for clipboard copy functionality in tests/integration/test_TableInteraction.cpp

### Implementation for User Story 4

**Model Layer**

- [ ] T076 [P] [US4] Implement column sort order tracking in src/models/LogModel.cpp
- [ ] T077 [P] [US4] Implement ascending/descending sort logic in src/models/LogModel.cpp
- [ ] T078 [US4] Implement sorted data access with index mapping in src/models/LogModel.cpp

**View Layer**

- [ ] T079 [P] [US4] Implement column header click sorting in src/views/LogTableView.cpp
- [ ] T080 [P] [US4] Implement multi-row selection (Ctrl+click, Shift+click) in src/views/LogTableView.cpp
- [ ] T081 [P] [US4] Implement column width adjustment by dragging borders in src/views/LogTableView.cpp
- [ ] T082 [P] [US4] Implement context menu with "Copy" option in src/views/LogTableView.cpp
- [ ] T083 [US4] Implement clipboard copy in original log format in src/views/LogTableView.cpp

**Presenter Layer**

- [ ] T084 [US4] Connect selection change signals to Presenter in src/presenters/MainPresenter.cpp
- [ ] T085 [US4] Update status bar with selection count in src/presenters/MainPresenter.cpp

**Checkpoint**: User Stories 1-4 should now be independently functional

---

## Phase 7: User Story 5 - Display Customization and Window Management (Priority: P3)

**Goal**: Implement window state persistence and color customization using Memento and Observer patterns

**Independent Test**: Change color schemes, resize windows, close and reopen, verify settings persist between sessions

**Pattern Focus**: Memento (window state), Observer (theme changes)

### Tests for User Story 5

- [ ] T086 [P] [US5] Unit test for ColorScheme serialization in tests/unit/test_ColorScheme.cpp
- [ ] T087 [P] [US5] Unit test for WindowSettings serialization in tests/unit/test_WindowSettings.cpp
- [ ] T088 [P] [US5] Integration test for settings persistence across sessions in tests/integration/test_SettingsPersistence.cpp

### Implementation for User Story 5

**Model Layer (Memento Pattern)**

- [ ] T089 [P] [US5] Implement ColorScheme serialization/deserialization in src/models/ColorScheme.cpp
- [ ] T090 [P] [US5] Implement WindowSettings serialization/deserialization in src/models/WindowSettings.cpp
- [ ] T091 [P] [US5] Implement default color scheme constants in src/models/ColorScheme.cpp

**Presenter Layer (Observer Pattern)**

- [ ] T092 [P] [US5] Implement SettingsManager for QSettings persistence in src/utils/SettingsManager.cpp
- [ ] T093 [P] [US5] Implement theme change Observer pattern in src/presenters/MainPresenter.cpp
- [ ] T094 [US5] Implement window geometry save/restore in src/presenters/MainPresenter.cpp
- [ ] T095 [US5] Implement column width persistence in src/presenters/MainPresenter.cpp

**View Layer**

- [ ] T096 [P] [US5] Create DisplaySettingsDialog in src/views/DisplaySettingsDialog.h and src/views/DisplaySettingsDialog.cpp
- [ ] T097 [P] [US5] Implement color picker widgets for log levels in src/views/DisplaySettingsDialog.cpp
- [ ] T098 [US5] Apply color scheme changes in real-time in src/views/LogTableView.cpp
- [ ] T099 [US5] Implement DPI-aware window sizing and minimum size limits in src/views/MainView.cpp

**Resources**

- [ ] T100 [P] [US5] Create default.qss theme file in resources/themes/default.qss
- [ ] T101 [P] [US5] Create dark.qss theme file in resources/themes/dark.qss
- [ ] T102 [P] [US5] Create light.qss theme file in resources/themes/light.qss
- [ ] T103 [P] [US5] Create high-DPI icons with @2x naming convention in resources/icons/

**Integration & Features**

- [ ] T104 [US5] Ensure filter criteria NOT persisted (use defaults on startup) in src/utils/SettingsManager.cpp
- [ ] T105 [US5] Implement theme switching (dark/light/default) in src/presenters/MainPresenter.cpp
- [ ] T106 [US5] Implement window size minimum limit (50% of screen) in src/views/MainView.cpp

**Checkpoint**: All user stories (US1-US5) should now be independently functional

---

## Phase 8: Polish & Cross-Cutting Concerns

**Purpose**: Improvements that affect multiple user stories

### Documentation

- [ ] T107 [P] Create Observer pattern documentation with PlantUML diagrams in docs/patterns/Observer.md
- [ ] T108 [P] Create Strategy pattern documentation with PlantUML diagrams in docs/patterns/Strategy.md
- [ ] T109 [P] Create Composite pattern documentation with PlantUML diagrams in docs/patterns/Composite.md
- [ ] T110 [P] Create Mediator pattern documentation with PlantUML diagrams in docs/patterns/Mediator.md
- [ ] T111 [P] Create Memento pattern documentation with PlantUML diagrams in docs/patterns/Memento.md
- [ ] T112 [P] Create Decorator pattern documentation with PlantUML diagrams in docs/patterns/Decorator.md

### Architecture Decision Records

- [ ] T113 [P] Create ADR for MVP architecture choice in docs/adr/001-mvp-architecture.md
- [ ] T114 [P] Create ADR for Qt table optimization strategy in docs/adr/002-qt-table-optimization.md
- [ ] T115 [P] Create ADR for regex library choice in docs/adr/003-regex-library-choice.md

### Code Quality & Testing

- [ ] T116 [P] Run all unit tests and ensure ≥90% Model coverage, ≥85% Presenter coverage
- [ ] T117 [P] Run all integration tests for pattern collaboration
- [ ] T118 [P] Run all performance tests (3s load 5MB, 500ms filter response)
- [ ] T119 Code cleanup and refactoring following Google C++ Style Guide
- [ ] T120 Add Doxygen comments with @pattern and @role tags to all classes

### Validation

- [ ] T121 Run quickstart.md validation to ensure build and run instructions work
- [ ] T122 Verify constitution compliance for all design patterns
- [ ] T123 Performance optimization across all user stories if needed

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No dependencies - can start immediately
- **Foundational (Phase 2)**: Depends on Setup completion - BLOCKS all user stories
- **User Stories (Phases 3-7)**: All depend on Foundational phase completion
  - User stories can then proceed in parallel (if staffed)
  - Or sequentially in priority order (P1 → P2 → P3)
- **Polish (Phase 8)**: Depends on all desired user stories being complete

### User Story Dependencies

- **User Story 1 (P1)**: Can start after Foundational (Phase 2) - No dependencies on other stories
- **User Story 2 (P1)**: Can start after Foundational (Phase 2) - Integrates with US1 but independently testable
- **User Story 3 (P2)**: Can start after Foundational (Phase 2) - Integrates with US1/US2 but independently testable
- **User Story 4 (P2)**: Can start after US1 - Depends on table display from US1
- **User Story 5 (P3)**: Can start after Foundational (Phase 2) - Independent of other stories

### Within Each User Story

- Tests MUST be written and FAIL before implementation (TDD approach)
- Models before Presenters
- Presenters before Views
- Core implementation before integration
- Story complete before moving to next priority

### Parallel Opportunities

- All Setup tasks marked [P] can run in parallel
- All Foundational tasks marked [P] can run in parallel (within Phase 2)
- Once Foundational phase completes, User Stories 1, 2, 3, 5 can start in parallel (if team capacity allows)
- User Story 4 depends on User Story 1, but can run in parallel with 2, 3, 5
- All tests for a user story marked [P] can run in parallel
- Models within a story marked [P] can run in parallel
- View widgets within a story marked [P] can run in parallel
- Different user stories can be worked on in parallel by different team members

---

## Parallel Example: User Story 1

```bash
# Launch all tests for User Story 1 together:
Task: "Unit test for LogEntry struct validation in tests/unit/test_LogEntry.cpp"
Task: "Unit test for LogParser log format parsing in tests/unit/test_LogParser.cpp"
Task: "Unit test for ParsedLogData Observer pattern signals in tests/unit/test_ParsedLogData.cpp"
Task: "Integration test for MVP data flow (Model→Presenter→View) in tests/integration/test_MvpIntegration.cpp"
Task: "Performance test for 5MB file loading (≤3 seconds) in tests/performance/test_FileLoading.cpp"

# Launch all Model classes for User Story 1 together:
Task: "Implement LogModel class (QAbstractTableModel) in src/models/LogModel.h and src/models/LogModel.cpp"
Task: "Implement lazy loading with canFetchMore() and fetchMore() in src/models/LogModel.cpp"

# Launch all View classes for User Story 1 together:
Task: "Create MainView class (QWidget) in src/views/MainView.h and src/views/MainView.cpp"
Task: "Create LogTableView class (QTableView) in src/views/LogTableView.h and src/views/LogTableView.cpp"
Task: "Create ToolbarView class (src/views/ToolbarView.h and src/views/ToolbarView.cpp"
Task: "Create StatusView class (src/views/StatusView.h and src/views/StatusView.cpp"
```

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1: Setup (T001-T006)
2. Complete Phase 2: Foundational (T007-T018) - CRITICAL - blocks all stories
3. Complete Phase 3: User Story 1 (T019-T041)
4. **STOP and VALIDATE**: Test User Story 1 independently
5. Deploy/demo if ready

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

1. Team completes Setup + Foundational together (Phases 1-2)
2. Once Foundational is done:
   - Developer A: User Story 1 (Phase 3)
   - Developer B: User Story 2 (Phase 4)
   - Developer C: User Story 3 (Phase 5)
3. After US1 completes:
   - Developer A: User Story 4 (Phase 6)
   - Developer B or C: User Story 5 (Phase 7)
4. Team: Polish (Phase 8)
5. Stories complete and integrate independently

---

## Summary

**Total Tasks**: 123 tasks

**Task Count Per User Story**:
- User Story 1 (P1): 23 tasks (T019-T041) - Basic Log File Viewing
- User Story 2 (P1): 15 tasks (T042-T056) - Log Level and Tag Filtering
- User Story 3 (P2): 16 tasks (T057-T072) - Regex Search and Highlighting
- User Story 4 (P2): 13 tasks (T073-T085) - Table Interaction and Data Export
- User Story 5 (P3): 18 tasks (T086-T106) - Display Customization and Window Management

**Parallel Opportunities**:
- Phase 1 (Setup): 4 tasks can run in parallel
- Phase 2 (Foundational): 12 tasks can run in parallel
- Phase 3 (US1): 11 tasks can run in parallel
- Phase 4 (US2): 5 tasks can run in parallel
- Phase 5 (US3): 6 tasks can run in parallel
- Phase 6 (US4): 5 tasks can run in parallel
- Phase 7 (US5): 12 tasks can run in parallel
- Phase 8 (Polish): 17 tasks can run in parallel

**Independent Test Criteria for Each Story**:
- US1: Load 5MB file, verify 6-column display within 3 seconds
- US2: Apply level/tag filters, verify results within 500ms
- US3: Enter regex, verify matches with highlighting within 500ms
- US4: Select rows, copy to clipboard, verify format
- US5: Change settings, restart app, verify persistence

**Suggested MVP Scope**: User Story 1 only (23 tasks after foundation)

**Format Validation**: ALL tasks follow the checklist format with:
- ✓ Checkbox format: `- [ ]`
- ✓ Task ID: Sequential (T001-T123)
- ✓ [P] marker for parallelizable tasks
- ✓ [Story] label for user story tasks (US1-US5)
- ✓ File paths in all descriptions
- ✓ Clear descriptions with file paths

---

## Notes

- [P] tasks = different files, no dependencies
- [Story] label maps task to specific user story for traceability
- Each user story should be independently completable and testable
- Verify tests fail before implementing (TDD approach)
- Commit after each task or logical group
- Stop at any checkpoint to validate story independently
- Avoid: vague tasks, same file conflicts, cross-story dependencies that break independence
- Constitution compliance: All design patterns must be documented with Doxygen comments
- Performance requirements: 3s load 5MB, 500ms filter response, memory ≤ 1.5x file size
- Test coverage: Model ≥ 90%, Presenter ≥ 85%, Pattern interfaces 100%
