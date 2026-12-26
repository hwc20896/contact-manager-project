# Contact Manager

**Contact Manager** is a keyboard-driven, full-screen terminal (TUI) contact management application written in C++23 for Windows. It stores up to 1,000 contacts in a CSV text file, validates every field, and protects data with atomic write-through snapshots and startup recovery.

English | [中文](README_zh.md)

## Overview

This project implements Topic 1 ("Contact Manager") of the C++ programming assignment. Instead of a traditional numbered console menu, it provides an interactive full-screen terminal interface with strict pagination, prefix search, inline editing, Chinese/UTF-8 input support, and immediate validation feedback.

## Key Features

- **Full-screen TUI** — ANSI escape sequences, alternate screen buffer, cursor hide/restore, colored highlights/alerts, and terminal bell for invalid actions.
- **Complete CRUD workflow** — browse the contact list, inspect full details, insert, edit, and delete contacts with confirmation.
- **Strict pagination** — 10 contacts per page; the cursor never flips pages automatically. `PageUp`/`PageDown` and the page bar switch pages while keeping the row offset.
- **Prefix search/filter** — filter contacts by **ID**, **Name**, or **Phone** directly from the list page. An empty filter shows all contacts.
- **Inline editing** — edit fields directly in place; Chinese characters are accepted through the Windows wide-character console API.
- **Validation and feedback** — required fields, duplicate names, capacity limit, phone/email formats, and CSV delimiter conflicts are all checked. Every detected error is reported at once, offending rows are highlighted in red, and alerts ring the terminal bell.
- **Persistent CSV storage** — contacts are stored in `contacts.csv` as readable comma-separated records.
- **Atomic crash recovery** — every mutation writes the full list to a staging file (`contacts.csv.tmp.new`) and atomically replaces `contacts.csv.tmp`; a failed write rolls the in-memory change back. A usable leftover snapshot at startup lets the user adopt or discard it; corrupted snapshots are ignored, and saving is disabled if the database cannot be loaded safely.
- **Logging** — timestamped DEBUG/INFO/WARN/ERROR log output is written to `debug.log` (truncated at each launch).
- **Unicode-aware, injection-safe display** — column widths are computed from Unicode display width so CJK characters align correctly in tables; untrusted text has control characters stripped and style markup escaped before printing.
- **Doxygen documentation** — source code is documented with Doxygen comments and can be built into HTML/LaTeX docs.

## Screens and Controls

The application has three pages; the Insert page is reused in **Edit** mode for existing contacts.

| Page | Purpose |
|------|---------|
| **List** | Paginated contact table, search/filter bar, insert/quit controls |
| **Detail** | Read-only view of all fields with Edit / Delete / Back actions |
| **Insert / Edit** | Form for creating a new contact or updating an existing one |

Page flow overview (also available as a Mermaid diagram in [`docs/page-navigation.mmd`](docs/page-navigation.mmd)):

- `List` → select a row → `Detail` → Edit → `Insert` (edit mode) → save → `Detail`
- `List` → select a row → `Detail` → Delete → confirm → `List`
- `List` → `+` → `Insert` → save → `List`
- `Insert` / `Edit` → `Esc` or `Cancel` → back to `List` / `Detail`
- `List` → `Esc` → quit (data is saved on normal exit)

### List Page

| Key | Action |
|-----|--------|
| `Up` / `Down` | Move focus within the current page: contact rows → page bar → search bar (and back). Does **not** cross pages automatically. |
| `PageUp` / `PageDown` | Previous / next page. When focus is on a contact row, the row offset inside the page is preserved; focus on the page bar or search bar stays there. |
| `Home` / `End` | Jump to the first / last contact |
| `Left` / `Right` (on page bar) | Previous / next page (rings the bell at the first/last page) |
| `Left` / `Right` (on search bar) | Switch search field among **ID** ↔ **Name** ↔ **Phone** (starts on **Name**; stops at the ends instead of wrapping) |
| `Enter` (on a contact row) | Open the Detail page for that contact |
| `Enter` (on search bar) | Edit the filter text (`Esc` or `Ctrl+C` cancels and keeps the current filter) |
| `+` | Open the Insert page (rejected with an alert when the list is full) |
| `Esc` | Quit the program (normal exit saves `contacts.csv`) |

Filter matching rules:

- **Name**: prefix match (`starts_with`).
- **Phone**: prefix match.
- **ID**: numeric prefix match (e.g. filter `1` matches IDs 1, 10–19, 100–199, …). A non-numeric ID filter yields no matches.
- An empty filter shows all contacts. Committing a new filter resets focus to the first row and first page.
- The filter text is shared across search fields: switching the field immediately re-evaluates matches without clearing the filter.
- The page title shows the total number of stored contacts; the table displays **ID**, **Name**, **Phone**, and **Group** columns, and the Detail page shows every field.
- When the list is empty or nothing matches, an in-table hint is displayed.

### Detail Page

| Key | Action |
|-----|--------|
| `Left` / `Right` | Cycle focus between **Edit**, **Delete**, and **Back** (starts on **Back**) |
| `Enter` | Activate the focused action |
| `Esc` | Return to the List page |

Details:

- Shows the read-only **ID** and all six stored fields; empty optional fields are displayed as `(empty)`.
- Values longer than 100 display columns are truncated in the view; user text is sanitized and cannot inject terminal escapes or style markup.
- Deleting opens a confirmation dialog that shows the contact name (truncated to 48 columns) and ID and defaults to the safe option **Cancel**:

  | Key | Action |
  |-----|--------|
  | `Left` / `Right` | Toggle between **Delete** and **Cancel** |
  | `Enter` | Confirm the current choice |
  | `Esc` | Cancel and keep the contact |

- If deletion fails, the page distinguishes between a missing contact and a failed snapshot write.

### Insert / Edit Page

| Key | Action |
|-----|--------|
| `Up` / `Down` | Move between fields and action buttons (insert mode starts on the read-only ID row; edit mode starts on **Name**) |
| `Enter` (on a field) | Edit the focused field in place; pressing `Enter` on the read-only ID row rings the bell |
| `Enter` (on action bar) | Execute **Insert** (or **Save** in edit mode) / **Cancel** |
| `Left` / `Right` (on action bar) | Toggle between the confirm and cancel buttons |
| `Esc` | Cancel and go back (to `List` from insert mode, to `Detail` from edit mode) |

Field editing:

- Printable characters, including Chinese, are accepted; `Backspace` deletes the last character.
- `Enter` commits the field; `Esc` or `Ctrl+C` cancels editing without changing the field.
- Submitting an empty line on an optional field (`Email`, `Address`, `Note`) clears it; submitting an empty line on a required field keeps the previous value.
- After committing a field, focus advances to the next field (except on the last field).
- Text typed into the edit line has control characters stripped for display, and stored text is rendered through the markup escaper, so typing `<32>` or `</>` is shown literally rather than changing colors.
- The **ID** row is read-only: in insert mode it shows `(auto-generated)` and is assigned automatically; in edit mode it shows the fixed ID zero-padded to four digits.
- On **Insert**/**Save**, all validations run and every detected error is listed, prefixed with field labels where applicable. Offending rows are highlighted in red (`!` when unselected) with red values; the draft is kept so it can be corrected.
- On success the program returns to `List` or `Detail` with a green message; cancelling returns with a yellow message.

## Data Model and Validation

Each record is a `Contact` with six stored fields; the read-only ID is carried alongside it in `DisplayContact`.

| Field | Stored in CSV | Rules |
|-------|:-------------:|-------|
| `id` | No | 1-based position in the contact list, displayed zero-padded to 4 digits (`0001`–`1000`). Always unique; not persisted. Deleting a record shifts the IDs of following records. |
| `name` | Yes | Required (non-empty after trimming), must be unique among all contacts, must not contain `,`. |
| `phone` | Yes | Required (non-empty after trimming), must be an 11-digit Mainland China mobile number: starts with `1`, second digit `3`–`9`, remaining characters all digits. Must not contain `,`. |
| `group` | Yes | Required (non-empty after trimming), must not contain `,`. |
| `email` | Yes | Optional; if non-empty (after trimming), must match `^[A-Za-z0-9._%+\-]+@[A-Za-z0-9.\-]+\.[A-Za-z]{2,}$`. Must not contain `,`. |
| `address` | Yes | Optional, must not contain `,`. |
| `note` | Yes | Optional, must not contain `,`. |

Additional constraints:

- **Capacity**: at most `1,000` contacts (`Constants::ValidContactSize`). Adding beyond the limit is rejected with an alert and by `ContactManager`.
- **Duplicate names**: rejected via a `std::unordered_set` index of existing names.
- **Delimiter rule**: commas are forbidden in every field because the CSV format has no quoting or escaping mechanism.
- **Length limits**: the suggested per-field caps (20/50/100 characters) are not enforced by validation; long values are truncated only for display (List cells to their column width, Detail values to 100 columns).
- **Error handling**: `Contact::validate()`, `addContact()`, and `updateContact()` return `std::expected<T, std::vector<ContactError>>`, so all validation failures are reported together; `deleteContact()` and `getContactVerbose()` return `std::expected<T, ContactError>`. If a snapshot write fails, the mutation is rolled back and `ContactError::PersistenceFailed` is returned. The UI maps error codes to human-readable alerts.

## File Format, Persistence and Recovery

The program works with files in its current working directory:

- `contacts.csv` — committed contact database.
- `contacts.csv.tmp` — recovery snapshot written on every mutation.
- `contacts.csv.tmp.new` — transient staging file used to replace `contacts.csv.tmp` atomically.
- `debug.log` — runtime log, truncated at each launch.

### CSV Format

One contact per line, no header row, saved with six comma-separated fields:

```text
name,phone,group,email,address,note
```

Optional fields are left empty, for example:

```text
Alice,13800138000,Friends,alice@example.com,Beijing,Met at university
Bob,13900139000,Family,,,
```

- When loading, a record may contain 3 to 6 comma-separated fields; omitted trailing optional fields are treated as empty. Fewer than 3 or more than 6 fields is malformed.
- Leading/trailing whitespace (spaces, tabs, `\r`) around fields is trimmed when loading.
- Empty lines are skipped.
- Malformed records (wrong field count, invalid fields, etc.) are skipped during loading and logged as warnings; duplicate names are also skipped and logged.
- Commas are forbidden inside field values; there is no quoting/escaping mechanism.
- A missing `contacts.csv` starts an empty list (a normal exit creates an empty file).
- If `contacts.csv` cannot be opened or read, or it contains records but none of them is valid, persistence is disabled for the whole session (`PersistenceFailed` on mutations, and exit will not overwrite the database).

### Crash-Safe Persistence

1. **Atomic write-through snapshot**: after every successful insert, update, or delete, the entire list is written to `contacts.csv.tmp.new`, flushed and closed, and then renamed over `contacts.csv.tmp`. If opening, writing, or renaming fails, the in-memory change is rolled back and the UI reports the save failure.
2. **Normal exit**: the `ContactManager` destructor writes a final snapshot and renames `contacts.csv.tmp` over `contacts.csv`, leaving no `.tmp` file behind.
3. **Abnormal exit**: if the process is terminated before normal shutdown (for example, closing the console window, pressing `Ctrl+C` outside field editing, a crash, or power loss), `contacts.csv.tmp` remains.
4. **Next startup**: the program checks for a leftover snapshot and validates it:
   - An unusable snapshot (empty, unreadable, containing a malformed record, or containing no valid record) is ignored, removed automatically, and logged as a warning; `contacts.csv` is loaded normally.
   - A usable snapshot shows a dialog:
     - **Adopt** (default): load the recovered snapshot.
     - **Discard**: delete `contacts.csv.tmp` and load `contacts.csv`.
     - `Left`/`Right` toggles the choice, `Enter` confirms, `Esc` discards.
5. **Load safety**: the program tracks whether loading was safe. If the database could not be opened, a read error occurred, or the file held records but none loaded, saving is disabled for the session so the existing database cannot be overwritten.

### Logging

`debug.log` is opened with `freopen("debug.log", "w", stderr)` at startup, so it is truncated at each launch. Messages use the form `YYYY-MM-DD HH:MM:SS [LEVEL] message` (UTC+8) with levels `DEBUG`, `INFO`, `WARN`, and `ERROR`. A `Debug` build defines `DEBUG_MODE` and logs from `DEBUG` upward; other builds log from `INFO` upward. Logs cover startup/recovery decisions, skipped records, navigation, validation failures, and persistence errors.

## Assignment Coverage

| Assignment Requirement | Implementation |
|------------------------|----------------|
| Contact data definition | `struct Contact` (name, phone, group, email, address, note) + `struct DisplayContact` (id + contact) |
| Technical route | `struct Contact` for data, `class ContactManager` for encapsulated data/operations |
| Array/list management, ≤ 1,000 records, unique IDs, no overflow | `std::vector<Contact>` with capacity check (`ValidContactSize = 1'000`); IDs are 1-based positions and therefore always unique; `addContact(contact, insertAt)` supports insertion at a given position with shifting, while the TUI appends at the end; deletion shifts following elements forward |
| Create and initialize from text file | Loads `contacts.csv` on startup; creates an empty list if missing; skips malformed lines with warnings; disables saving if the file cannot be loaded safely |
| Add contact | Insert page; duplicate name, empty required fields, full capacity, and format errors are rejected with alerts; all errors are reported together |
| Delete contact | Detail page Delete action with confirmation dialog (default Cancel); `ContactManager` provides delete-by-ID and delete-by-name overloads; header count updates automatically |
| Update contact | Edit mode reusing Insert page; ID preserved; duplicate-name check on rename; all fields editable |
| Query and display | List page table with strict 10-per-page pagination; prefix filter by ID / Name / Phone; Detail page shows all fields; empty/no-match hints |
| Save and load | `contacts.csv` with comma-separated fields; empty lines skipped; malformed lines logged; automatic save on exit; atomic write-through `.tmp` snapshot for crash recovery |
| Menu and input validation | Full-screen keyboard TUI replaces the numbered menu (allowed by the brief); every action validates input and shows alerts/bell on errors |
| Optional extensions | CSV storage, timestamped operation logging (`debug.log`), crash recovery, Unicode/CJK-aware TUI, Doxygen documentation |

Implementation notes relative to the brief:

- The interface is a full-screen TUI with direct key controls instead of the suggested numbered menu.
- Storage uses `contacts.csv` with six comma-separated fields (`name,phone,group,email,address,note`) instead of `contacts.txt` with `|` separators. The format is documented above.
- `id` is a positional index rather than a field stored in the file; deleting an earlier contact renumbers subsequent contacts.
- Phone validation is stricter than the brief's "digits, hyphens, spaces": only 11-digit Mainland China mobile numbers are accepted.
- Search is prefix-based; arbitrary substring search, sorting, batch deletion, and a dedicated group-statistics view are not implemented.
- Suggested per-field text length caps (20/50/100) are not enforced by validation; table cells truncate long values to their column width and the Detail page truncates to 100 columns.
- `ContactManager::addContact` supports a positional `insertAt` argument, but the Insert page always appends new contacts at the end.

## Architecture and Project Structure

```text
main.cpp                     Entry point; sets UTF-8 console code pages, redirects stderr to debug.log, starts Displayer
src/
  contact-manager.hpp/.cpp   CRUD, prefix queries, capacity/uniqueness checks, atomic snapshot + recovery
  displayer.hpp/.cpp         Page state machine, navigation dispatch, owns Terminal/ContactManager
  terminal.hpp/.cpp          ANSI screen control, SGR markup rendering, key reading, inline UTF-8/Chinese line editing
  common/
    contact.hpp/.cpp         Contact/DisplayContact, ContactError, validation, CSV record conversion
    logger.hpp               Singleton timestamped logger (stderr -> debug.log)
  pages/
    ipage.hpp                IPage interface: render / handleInput / onEnter
    navigation.hpp           NavRequest page transition descriptor
    list.hpp/.cpp            List page: pagination, search/filter bar, insert/quit
    detail.hpp/.cpp          Detail page: read-only fields, edit/delete/back, delete dialog
    insert.hpp/.cpp          Insert/Edit form page, validation alerts
  utils/
    constants.hpp            Email regex, field counts, capacity, ANSI escapes, menu enum
    dialogs.hpp              Box dialog templates and helpers
    functions.hpp            String trim/split, phone validation, button styling
    keypress.hpp             Key enum
    text.hpp                 UTF-8 decoding, display width, truncation, padding, control stripping, markup escaping
tests/
  test-utils.hpp             Constexpr equality assertion helpers (not yet wired into CTest)
docs/
  page-navigation.mmd        Mermaid page navigation diagram
  doxygen/                   Generated Doxygen output (HTML/LaTeX; git-ignored)
experiments/                 Standalone prototypes used during development (not built)
Doxyfile                     Doxygen configuration
CMakeLists.txt               CMake build configuration
```

Design highlights:

- **Page interface**: `Pages::IPage` exposes `render()`, `handleInput()`, and `onEnter()`. Each page returns a `NavRequest` describing the next menu, optional status message/color, and optional subject contact ID; `Displayer` owns the single page-switching loop.
- **Deferred navigation**: input handlers return a navigation request instead of switching pages directly, keeping rendering and navigation logic separated.
- **Style markup and safe display**: `Terminal` parses `<params>` SGR tags and `</>` close tags with a local style stack, and resets styling after every `write()`. `<<` produces a literal `<`. Untrusted content is passed through `Text::sanitizeForDisplay()` (strip C0/DEL control characters and double every `<`) before display, so stored text cannot inject ANSI sequences or open/close styles. Width helpers `styledDisplayWidth()` and `padRightStyled()` ignore ANSI/markup when computing alignment.
- **Unicode layout and input**: `Text::displayWidth()` / `truncateTo()` / `padRight()` compute terminal column widths from UTF-8 code points; `Terminal::readLine()` edits text as `std::wstring` via `ReadConsoleW` so Chinese input is not corrupted. If standard input is not a real console (e.g. redirected stdin or some IDE run consoles), it falls back to `std::getline(std::cin, …)` with limited line editing.
- **Error types**: `std::expected` with `ContactError` avoids exceptions and gives the UI explicit failure reasons; multiple validation errors are aggregated and failed snapshots roll back mutations.
- **No external runtime dependencies**: C++ standard library + Windows Console API only.

## Requirements and Build

### Prerequisites

- **Windows** (the terminal layer uses `windows.h`, `conio.h`, and the Win32 Console API).
- **C++23 compiler**; developed and tested with GCC from **MSYS2 UCRT64** (`ucrt64/bin/g++`).
- **CMake 3.20+** (required value for `CXX_STANDARD 23` and as required by `CMakeLists.txt`) and **Ninja** (optional, used in the tested setup).
- `stdc++exp` library (GCC/libstdc++ companion library; in this project it provides the `std::print`/`std::println` terminal backend, e.g. `std::__open_terminal` and `std::__write_to_terminal`; linked by `CMakeLists.txt`).
- **A true Windows console** (Windows Terminal, conhost, PowerShell, CMD) of at least about **120 columns × 30 rows** is recommended: the Detail box is 119 columns wide, the List table is 82 columns wide, and the Insert/Edit page is about 50 columns wide.

### Build and Run

From the repository root in an MSYS2 UCRT64 (or compatible) shell:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
.\build\contact_manager.exe
```

Or with CLion: open the repository, select the MSYS2 UCRT64 toolchain, and run the `contact_manager` target.

Notes:

- The project compiles with `-Wall -Wextra -Werror`; warnings are treated as errors.
- `CMakeLists.txt` currently passes GCC-style flags and links `stdc++exp`, so build with the GCC toolchain (MSYS2 UCRT64).
- A `Debug` build defines `DEBUG_MODE` and enables `DEBUG`-level logging.
- Data files (`contacts.csv`, `contacts.csv.tmp`, transient `contacts.csv.tmp.new`) and `debug.log` are created in the working directory from which the executable is launched.
- For full inline editing (including `Esc`/`Ctrl+C` cancellation and pre-filled values), run in a real Windows console. When stdin is redirected or piped, editing falls back to `std::getline` and certain features (such as cancelling with `Esc`) are unavailable.
- If the executable is started outside the MSYS2 shell, make sure the required runtime DLLs (e.g. `ucrt64/bin` in `PATH`) are available.

### Testing

`tests/test-utils.hpp` provides lightweight `constexpr` assertion helpers (`expectEqual`, `expectNotEqual`) intended for a macro/CTest-based test suite without external libraries. Automated tests and a CTest target are not wired into `CMakeLists.txt` yet.

## Documentation

- API documentation is configured in [`Doxyfile`](Doxyfile). It scans `main.cpp`, `src/`, `README.md`, and `README_zh.md`, uses `README.md` as the main page, and outputs HTML/LaTeX under `docs/doxygen/` (git-ignored). Run from the repository root:

  ```powershell
  doxygen Doxyfile
  ```

  The HTML entry point is `docs/doxygen/html/index.html`. `HAVE_DOT = YES` is already set in `Doxyfile`; Graphviz's `dot` must be installed and on `PATH` (or configure `DOT_PATH`) to generate class collaboration/inheritance diagrams.
- [`docs/page-navigation.mmd`](docs/page-navigation.mmd) is a Mermaid diagram of the page navigation flow; preview it with a Mermaid-capable viewer (Doxygen does not render Mermaid).
