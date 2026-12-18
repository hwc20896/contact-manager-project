# Contact Manager

**Contact Manager** is a keyboard-driven, full-screen terminal (TUI) contact management application written in C++23 for Windows. It stores up to 1,000 contacts in a CSV text file, validates every field, and protects against data loss with a write-through recovery snapshot.

English | [中文](README_zh.md)

## Overview

This project implements Topic 1 ("Contact Manager") of the C++ programming assignment. Instead of a traditional numbered console menu, it provides an interactive full-screen terminal interface with strict pagination, prefix search, inline editing, Chinese/UTF-8 input support, and immediate validation feedback.

## Key Features

- **Full-screen TUI** — ANSI escape sequences, alternate screen buffer, cursor hide/restore, colored highlights/alerts, and terminal bell for invalid actions.
- **Complete CRUD workflow** — browse the contact list, inspect full details, insert, edit, and delete contacts with confirmation.
- **Strict pagination** — 10 contacts per page; the cursor never flips pages automatically. `PageUp`/`PageDown` and the page bar switch pages while keeping the row offset.
- **Prefix search/filter** — filter contacts by **Name**, **Phone**, or **ID** directly from the list page. An empty filter shows all contacts.
- **Inline editing** — edit fields directly in place; Chinese characters are accepted through the Windows wide-character console API.
- **Validation and feedback** — required fields, duplicate names, capacity limit, phone/email formats, and CSV delimiter conflicts are checked with clear red alerts.
- **Persistent CSV storage** — contacts are stored in `contacts.csv` as readable comma-separated records.
- **Crash recovery** — every mutation updates `contacts.csv.tmp`; a leftover snapshot at startup lets the user adopt recovered data or discard it.
- **Logging** — timestamped INFO/WARN/ERROR log output is written to `debug.log`.
- **Unicode-aware layout** — column widths are computed from Unicode display width, so CJK characters align correctly in tables.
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
- `List` → `Esc` → quit (data is saved on normal exit)

### List Page

| Key | Action |
|-----|--------|
| `Up` / `Down` | Move focus within the current page: contact rows → page bar → search bar (and back). Does **not** cross pages automatically. |
| `PageUp` / `PageDown` | Previous / next page, preserving the row offset inside the page |
| `Home` / `End` | Jump to the first / last contact |
| `Left` / `Right` (on page bar) | Previous / next page |
| `Left` / `Right` (on search bar) | Switch search field: **Name** → **Phone** → **ID** |
| `Enter` (on a contact row) | Open the Detail page for that contact |
| `Enter` (on search bar) | Edit the filter text |
| `+` | Open the Insert page (rejected with an alert when the list is full) |
| `Esc` | Quit the program (normal exit saves `contacts.csv`) |

Filter matching rules:

- **Name**: prefix match (`starts_with`).
- **Phone**: prefix match.
- **ID**: numeric prefix match (e.g. filter `1` matches IDs 1, 10–19, 100–199, …). A non-numeric ID filter yields no matches.
- An empty filter shows all contacts. Committing a new filter resets the cursor to the first row and first page.
- The table shows **ID**, **Name**, **Phone**, and **Group**; the detail page shows every field.
- When the list is empty or nothing matches, an in-table hint is displayed.

### Detail Page

| Key | Action |
|-----|--------|
| `Left` / `Right` | Cycle focus between **Edit**, **Delete**, and **Back** (starts on **Back**) |
| `Enter` | Activate the focused action |
| `Esc` | Return to the List page |

Deleting opens a confirmation dialog that defaults to the safe option **Cancel**:

| Key | Action |
|-----|--------|
| `Left` / `Right` | Toggle between **Delete** and **Cancel** |
| `Enter` | Confirm the current choice |
| `Esc` | Cancel and keep the contact |

### Insert / Edit Page

| Key | Action |
|-----|--------|
| `Up` / `Down` | Move between fields and action buttons |
| `Enter` (on a field) | Edit the focused field in place |
| `Enter` (on action bar) | Execute **Insert** (or **Save** in edit mode) / **Cancel** |
| `Left` / `Right` (on action bar) | Toggle between the confirm and cancel buttons |
| `Esc` | Cancel and go back (to `List` from insert mode, to `Detail` from edit mode) |

Field editing:

- Printable characters, including Chinese, are accepted; `Backspace` deletes the last character.
- `Enter` commits the field; `Esc` or `Ctrl+C` cancels editing without changing the field.
- Submitting an empty line on an optional field (`Email`, `Address`, `Note`) clears it; submitting an empty line on a required field keeps the previous value.
- After committing a field, focus advances to the next field (except on the last field).
- The **ID** row is read-only: in insert mode it shows `(default)` and is assigned automatically; in edit mode it shows the fixed ID.
- On **Insert**/**Save**, all validations run. On success the program returns to `List` or `Detail` with a green message; on failure a red alert explains the error and the draft is kept so it can be corrected.

## Data Model and Validation

Each record is a `Contact` with six stored fields; the read-only ID is carried alongside it in `DisplayContact`.

| Field | Stored in CSV | Rules |
|-------|:-------------:|-------|
| `id` | No | 1-based position in the contact list, displayed zero-padded to 4 digits (`0001`–`1000`). Always unique; not persisted. Deleting a record shifts the IDs of following records. |
| `name` | Yes | Required (non-empty), must be unique among all contacts, must not contain `,`. |
| `phone` | Yes | If non-empty, must be an 11-digit Mainland China mobile number: starts with `1`, second digit `3`–`9`, all remaining characters digits. Must not contain `,`. |
| `group` | Yes | Required (non-empty), must not contain `,`. |
| `email` | Yes | Optional; if non-empty, must match `^[A-Za-z0-9._%+\-]+@[A-Za-z0-9.\-]+\.[A-Za-z]{2,}$`. Must not contain `,`. |
| `address` | Yes | Optional, must not contain `,`. |
| `note` | Yes | Optional, must not contain `,`. |

Additional constraints:

- **Capacity**: at most `1,000` contacts (`Constants::ValidContactSize`). Adding beyond the limit is rejected with an alert and by `ContactManager`.
- **Duplicate names**: rejected via a `std::unordered_set` index of existing names.
- **Error handling**: validation and storage operations return `std::expected<T, ContactError>`; the UI maps `ContactError` values to human-readable alerts.

## File Format, Persistence and Recovery

The program works with files in its current working directory:

- `contacts.csv` — committed contact database.
- `contacts.csv.tmp` — recovery snapshot written on every mutation.
- `debug.log` — runtime log, truncated at each launch.

### CSV Format

One contact per line, no header row, exactly six comma-separated fields:

```text
name,phone,group,email,address,note
```

Optional fields are left empty, for example:

```text
Alice,13800138000,Friends,alice@example.com,Beijing,Met at university
Bob,13900139000,Family,,,
```

- Leading/trailing whitespace around fields is trimmed when loading.
- Empty lines are skipped.
- Malformed records (wrong field count, invalid fields, duplicate names, etc.) are skipped during loading and logged as warnings.
- Commas are forbidden inside field values; there is no quoting/escaping mechanism.
- A missing `contacts.csv` starts an empty list.

### Crash-Safe Persistence

1. **Write-through snapshot**: after every successful insert, update, or delete, the entire list is rewritten to `contacts.csv.tmp`.
2. **Normal exit**: `ContactManager` writes a final snapshot and renames `contacts.csv.tmp` over `contacts.csv`, leaving no `.tmp` file behind.
3. **Abnormal exit**: if the process is terminated before normal shutdown (for example, closing the console window without quitting via `Esc` from the List page or `Ctrl+C`), `contacts.csv.tmp` remains.
4. **Next startup**: the program detects the leftover snapshot and shows a dialog:
   - **Adopt** (default): load the recovered snapshot.
   - **Discard**: delete `contacts.csv.tmp` and load `contacts.csv`.
   - `Left`/`Right` toggles the choice, `Enter` confirms, `Esc` discards.

### Logging

`debug.log` receives timestamped messages in the form `YYYY-MM-DD HH:MM:SS [LEVEL] message`. A `Debug` build defines `DEBUG_MODE` and logs `DEBUG` messages; `Release` builds log from `INFO` upward.

## Assignment Coverage

| Assignment Requirement | Implementation |
|------------------------|----------------|
| Contact data definition | `struct Contact` (name, phone, group, email, address, note) + `struct DisplayContact` (id + contact) |
| Technical route | `struct Contact` for data, `class ContactManager` for encapsulated data/operations |
| Array/list management, ≤ 1,000 records, unique IDs, no overflow | `std::vector<Contact>` with capacity check (`ValidContactSize = 1'000`); IDs are 1-based positions and therefore always unique; insertion/deletion use shifting semantics |
| Create and initialize from text file | Loads `contacts.csv` on startup; creates an empty list if missing |
| Add contact | Insert page; duplicate name, empty required fields, full capacity, format errors are rejected with alerts |
| Delete contact | Detail page Delete action with confirmation dialog (default Cancel); `ContactManager` provides delete-by-ID and delete-by-name overloads; list count updates automatically |
| Update contact | Edit mode reusing Insert page; ID preserved; duplicate-name check on rename |
| Query and display | List page table with strict 10-per-page pagination; prefix filter by Name / Phone / ID; Detail page shows all fields; empty/no-match hints |
| Save and load | `contacts.csv` with comma-separated fields; empty lines skipped; malformed lines logged; automatic save on exit; write-through `.tmp` snapshot for crash recovery |
| Menu and input validation | Full-screen keyboard TUI replaces the numbered menu (allowed by the brief); every action validates input and shows alerts/bell on errors |
| Optional extensions | CSV storage, timestamped operation logging (`debug.log`), crash recovery, Unicode/CJK-aware TUI, Doxygen documentation |

Implementation notes relative to the brief:

- The interface is a full-screen TUI with direct key controls instead of the suggested numbered menu.
- Storage uses `contacts.csv` with comma-separated fields (`name,phone,group,email,address,note`) instead of `contacts.txt` with `|` separators. The format is documented above.
- `id` is a positional index rather than a field stored in the file; deleting an earlier contact renumbers subsequent contacts.
- Search is prefix-based; arbitrary substring search, sorting, batch deletion, and a dedicated group-statistics view are not implemented.
- Suggested per-field text length caps (20/50/100) are not enforced by validation; table cells truncate long values to their column width for display.

## Architecture and Project Structure

```text
main.cpp                     Entry point; sets UTF-8 console code pages, logger, starts Displayer
src/
  contact-manager.hpp/.cpp   CRUD, prefix queries, capacity/uniqueness checks, snapshot + recovery
  displayer.hpp/.cpp         Page state machine, navigation dispatch, owns Terminal/ContactManager
  terminal.hpp/.cpp          ANSI screen control, key reading, inline UTF-8/Chinese line editing
  common/
    contact.hpp/.cpp         Contact/DisplayContact, ContactError, validation, CSV record conversion
    logger.hpp               Singleton timestamped logger
  pages/
    ipage.hpp                IPage interface: render / handleInput / onEnter
    navigation.hpp           NavRequest page transition descriptor
    list.hpp/.cpp            List page: pagination, search bar, insert/quit
    detail.hpp/.cpp          Detail page: read-only fields, edit/delete/back, delete dialog
    insert.hpp/.cpp          Insert/Edit form page, validation alerts
  utils/
    constants.hpp            Regex, field counts, capacity, ANSI escapes, menu enum/text
    dialogs.hpp              Box dialog templates and helpers
    functions.hpp            String trim/split, phone/email validation, button styling
    keypress.hpp             Key enum
    macros.hpp               GLOBAL_STRING/GLOBAL_VAR/GLOBAL_ARRAY helpers
    text.hpp                 UTF-8 decoding, display width, truncation, padding
docs/
  page-navigation.mmd        Mermaid page navigation diagram
  doxygen/                   Generated Doxygen output (HTML/LaTeX)
Doxyfile                     Doxygen configuration
CMakeLists.txt               CMake build configuration
```

Design highlights:

- **Page interface**: `Pages::IPage` exposes `render()`, `handleInput()`, and `onEnter()`. Each page returns a `NavRequest` describing the next menu, optional status message/color, and optional subject contact ID; `Displayer` owns the single page-switching loop.
- **Deferred navigation**: input handlers return a navigation request instead of switching pages directly, keeping rendering and navigation logic separated.
- **Error types**: `std::expected` with `ContactError` avoids exceptions and gives the UI explicit failure reasons.
- **Unicode layout**: `Text::displayWidth()` / `truncateTo()` / `padRight()` compute terminal column widths from UTF-8 code points, and `Terminal::readLine()` edits text as `std::wstring` so Chinese input is not corrupted.
- **No external runtime dependencies**: C++ standard library + Windows Console API only.

## Requirements and Build

### Prerequisites

- **Windows** (the terminal layer uses `windows.h`, `conio.h`, and Win32 Console API).
- **C++23 compiler**; developed and tested with GCC from **MSYS2 UCRT64** (`ucrt64/bin/g++`).
- **CMake 3.20+** (needed for the `CXX_STANDARD 23` value; as required by `CMakeLists.txt`) and **Ninja** (optional, used in the tested setup).
- `stdc++exp` library (GCC/libstdc++ companion library; in this project it provides the `std::print`/`std::println` terminal backend, e.g. `std::__open_terminal` and `std::__write_to_terminal`; linked by `CMakeLists.txt`).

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
- A `Debug` build defines `DEBUG_MODE` and enables `DEBUG`-level logging.
- Data files (`contacts.csv`, `contacts.csv.tmp`) and `debug.log` are created in the working directory from which the executable is launched.
- If the executable is started outside the MSYS2 shell, make sure the required runtime DLLs (e.g. `ucrt64/bin` in `PATH`) are available.

## Documentation

- API documentation is configured in [`Doxyfile`](Doxyfile). It scans `main.cpp`, `src/`, and `README.md`, uses `README.md` as the main page, and outputs HTML/LaTeX under `docs/doxygen/`. Run from the repository root:

  ```powershell
  doxygen Doxyfile
  ```

  The HTML entry point is `docs/doxygen/html/index.html`. Enable `HAVE_DOT = YES` (and configure `DOT_PATH` if Graphviz is not on `PATH`) to generate class collaboration/inheritance diagrams with Graphviz.
- [`docs/page-navigation.mmd`](docs/page-navigation.mmd) is a Mermaid diagram of the page navigation flow; preview it with a Mermaid-capable viewer (Doxygen does not render Mermaid).
