# Working Hours

<img src="source/working-hours.svg" align="right" width="72" height="72" alt="">

**English** · [Українська](README.uk.md)

A Linux desktop calendar for tracking shifts, estimating pay and seeing how much you’re still owed.[^why] It works offline, stores your calendar locally and has no ads or accounts.

**[Download for Linux x86-64](https://github.com/Piroronchina/Working_Hours/releases/download/v1.8/WorkingHours-1.8-Linux-x86_64.zip)** · [Source code](https://github.com/Piroronchina/Working_Hours/releases/download/v1.8/WorkingHours-1.8-source.zip) · [All releases](https://github.com/Piroronchina/Working_Hours/releases)

**How it was made**  
I described the shift patterns, pay rules and interface I wanted. OpenAI Codex generated the application code and tests using AI. This repository contains the source for **version 1.8**. It supports Linux only. Windows and macOS are unsupported.

## What you can do

| Task | How to use Working Hours |
| --- | --- |
| Plan your schedule | Save up to three shift presets, choose their weekly rotation and select weekdays. Fill up to 366 days at once. |
| Calculate earnings | Enter hourly rates, breaks and multipliers. Include overtime, bonuses and deductions. An overnight shift counts towards the date it started. |
| Record sick leave or vacation | Choose a day or a date range and a pay rule. Preview the number of days and total pay before saving. |
| Check payments | Mark entries as paid and see the outstanding balance for the month. Each currency has its own totals. |
| Review the year | Compare hours and earnings across months, open a month in the calendar or export a CSV report. |

The interface is available in Ukrainian and English, with light and dark themes.

## Installation and launch

### Run the Linux build

1. Download [WorkingHours-1.8-Linux-x86_64.zip](https://github.com/Piroronchina/Working_Hours/releases/download/v1.8/WorkingHours-1.8-Linux-x86_64.zip).
2. Extract **the entire archive**, open the `WorkingHours` folder and double-click `WorkingHours`. If your file manager dropped the executable permission, run these commands in a terminal in that folder.

```sh
chmod +x ./WorkingHours
./WorkingHours
```

The build needs a Linux desktop, GTK 3.24, SQLite 3, glibc 2.34 or later and libstdc++ with `GLIBCXX_3.4.29`. The icons use GdkPixbuf’s SVG loader. If the window does not appear, run `./WorkingHours` in a terminal to see the error.

**The first launch is in Ukrainian.** Click the gear at the top and select **Мова → English → Зберегти**. The language changes immediately.

### Add a menu shortcut or update the app

To add Working Hours to the applications menu, run the [installer](install-menu.sh) from the directory containing the executable. Use your regular account without `sudo`.

```sh
sh ./install-menu.sh
```

The installer copies the executable and icon into your user data directory and creates a menu shortcut.

**To update an installed copy**, first save a full backup with `Ctrl+E`. Close the app, extract the new archive and run the same command from the new folder. The installer leaves your calendar and settings in place.

## Using the calendar

1. **Set your pay.** Click the gear, choose a currency and enter your hourly rate and unpaid break length. Use `0` minutes for a paid break. Settings also lets you switch between Ukrainian and English or light and dark themes.
2. **Log a shift.** Select a date and use a quick button or press `1`, `2` or `3`. The default times are 06:00–14:00, 14:00–22:00 and 22:00–06:00. For a one-off entry, double-click the day or press `Ctrl+N`. You can set the time, rate, break, multiplier and a note.
3. **Record overtime.** Open the entry on the right, keep its regular end time and click **Add overtime**. Enter the extra hours, minutes and multiplier. The app checks the entire interval for overlapping shifts.
4. **Track payments.** Click **Add bonus** to record income without hours. For a deduction, choose **Add entry → Deduction** and enter a positive amount. Mark individual entries or a whole month as paid. When a month has multiple currencies, use **Payments by currency**. Payment status changes the outstanding balance and leaves earnings intact.

### Shift presets and rotation

In **Settings → Shift presets**, choose each shift’s hours, such as 07:00–15:00, and its multiplier. The quick buttons, shortcuts and automatic schedule use the same presets. Changes to the defaults apply to new entries only.

Select a date in a week whose shift you know. Open **Fill schedule → Shifts**. Choose one, two or three shifts, set their weekly order, select the workdays and choose a range of up to 366 days. For example, **1 → 3 → 2** rotates through morning, night and afternoon weeks. Click **Add shifts**.

Weeks start on Monday. The app remembers the cycle and extends it in either direction across months and years. It skips days with work or paid leave and avoids overlaps. Press `Ctrl+Z` immediately after filling to undo the whole batch.

### Sick leave and vacation

Open **Settings → Sick leave & vacation**. Choose **Multiplier** or **Fixed amount** for each type, enter its value and check the daily preview. A multiplier applies to eight hours at the base hourly rate, regardless of shift length or shift multiplier.

Select a date and click **Sick leave** or **Vacation** below the shift buttons. If shifts start on that date, the app asks before replacing them and their overtime. Bonuses and deductions remain. The new leave entry starts unpaid. Click the same button again to edit it. Press `Ctrl+Z` immediately after replacement to restore the previous entries.

To enter several days at once, open **Fill schedule** and select **Sick leave** or **Vacation**. Set the first and last dates, both inclusive, up to 366 days at a time. Select the weekdays and check the number of days and total pay. For example, **1–12 January 2027** gives 8 days with Monday to Friday selected or 12 with all seven days selected. Click **Add sick leave** or **Add vacation**.

The app skips dates with shifts by default. To change a schedule you already filled, select **Replace shifts on selected days** and confirm once for the whole range. This replaces shifts and their overtime by shift start date. Bonuses, deductions, existing leave and your weekly rotation stay intact. Press `Ctrl+Z` immediately after saving to undo the whole batch.

## How pay is calculated

- **Regular pay** equals the hours remaining after the unpaid break multiplied by the hourly rate and shift multiplier.
- **Overtime** starts at the regular end time and can last from 1 minute to 23 hours 59 minutes. Overtime hours use the base hourly rate and a separate overtime multiplier. For example, ×2 overtime on a ×1.5 night shift pays twice the base rate.
- **Earnings** include shift pay with overtime, sick leave, vacation and bonuses, less deductions. Paid leave adds earnings without increasing worked hours. Enter a net hourly rate to estimate take-home pay. The app does not calculate taxes or contributions.

The examples use a rate of **24.50 PLN per hour** and the default shift times.

| Entry | Hours worked | Earnings |
| --- | ---: | ---: |
| 06:00–14:00 | 8 h | 196.00 zł |
| 06:00–14:00 plus 2 overtime hours at ×1.5 | 10 h | 269.50 zł |
| 22:00–06:00 at ×1.5 | 8 h | 294.00 zł |
| The same night shift with a 30-minute unpaid break | 7 h 30 min | 275.63 zł |
| One sick day at ×0.8 | 0 h | 156.80 zł |
| One vacation day at a fixed 175 PLN | 0 h | 175.00 zł |

An overnight shift and its overtime belong to the start date. A shift from 22:00 on 31 December to 06:00 on 1 January counts as eight hours in December. Durations use clock time without daylight saving adjustments.

Multipliers must be positive. Both languages accept a point or comma and up to six decimal places, such as `0.8`, `1,25` or `2.375`. The app rounds the combined pay once per shift at the currency’s precision.

## Currencies, analytics and export

Search 165 currencies and units of account by name, code or symbol. Choose a default in Settings or select one next to the date for a single new entry. Saved entries keep their currency. Enter the new hourly rate when switching currencies. A 196 zł shift and a €50 bonus appear as two separate amounts without currency conversion.

Press `Ctrl+Tab` and choose a year. Bars compare monthly earnings within each currency. The table shows hours, earnings and payments. Filter by currency to see its outstanding balance or click a month to open the calendar.

Press `Ctrl+E` to export monthly entries or an annual report as CSV. The annual export includes all currencies regardless of the filter. Overtime is listed separately and already included in hours and pay. The annual report also gives days and amounts for sick leave and vacation. CSV files use UTF-8 and semicolon delimiters. Headings and decimal separators follow your interface language. Entry dates use `YYYY-MM-DD`.

## Back up and restore the calendar

Press `Ctrl+E` and choose **Backup · Full calendar** for a **complete copy of all months and settings**. Save the SQLite file outside the program directory. CSV files are for reports. The app archive contains no personal calendar. Backups and exports are unencrypted, so keep them out of public repositories.

The database normally lives at `~/.local/share/zminy/calendar.sqlite3`. If `XDG_DATA_HOME` is an absolute path, the app uses `$XDG_DATA_HOME/zminy/calendar.sqlite3`. The original `zminy` directory name keeps older calendars accessible. Check the active path in the export dialog.

1. To restore a backup, close Working Hours. If the `zminy` directory does not exist yet, start the app once and close it.
2. Move the current `calendar.sqlite3` and any accompanying `calendar.sqlite3-wal`, `calendar.sqlite3-shm` and `calendar.sqlite3-journal` files to a separate empty directory.
3. Copy your backup into the `zminy` directory as `calendar.sqlite3`. Open the app and check your entries.

Calendars with sick leave or vacation require version 1.7 or later. To return to an earlier version, keep the current database separately and restore your pre-upgrade backup.

## Uninstall

Close Working Hours and open a terminal in the directory containing [uninstall.sh](uninstall.sh). Use the same account that installed the app and run the script without `sudo`.

```sh
sh ./uninstall.sh
```

The script removes the copy installed by `install-menu.sh`, its icon and its menu shortcut. It displays the calendar path and asks whether to keep the database.

- **Enter** keeps your entries and settings. The calendar reopens automatically after reinstallation.
- **n**, followed by **DELETE** on a separate line, also permanently erases the database. Make a full backup beforehand if you want to restore the calendar later.
- **q** cancels. If there is no database yet, the script asks you to confirm removing the app itself.

The script uses `flock` from `util-linux` to check whether the calendar is open. If only the database remains, run the script again to choose what to do with it. The archive, extracted folder, exports and separate backups stay in place. If you ran the app directly from the extracted folder, check that folder for personal files and remove it manually when you are finished with it.

## Keyboard shortcuts

| Keys | Action |
| --- | --- |
| `1`, `2`, `3` | Add the corresponding shift to the selected day |
| `Ctrl+N` | Add an entry |
| `Ctrl+Z` | Undo the last action in the current session |
| `Ctrl+E` | Export or back up |
| `Ctrl+Tab` | Switch between Calendar and Analytics |
| `Ctrl+T` | Switch theme |
| Arrow keys | Select a day in Calendar or a month in Analytics |
| `Enter` | Open the selected month in Analytics |
| Mouse wheel | Move by month in Calendar or by year in Analytics. Scroll up to go back and down to go forward |
| `Page Up`, `Page Down` | Move between months or years |
| `Home` | Go to today or the current year |
| `Esc` | Close a dialog |

## Source guide for developers and AI agents

Run `sh source/test.sh` before making changes. Use the table to find the relevant module, add a case to the matching test, then run the tests and build again. Try the interface with a separate test calendar using the command at the end of this guide.

The app is built as a single C++17 translation unit. [main.cpp](source/main.cpp) starts GTK and creates `z::App`. Most of the implementation is in headers under [source/](source/).

| If you want to change… | Start here |
| --- | --- |
| Shift validation, rotation, pay or aggregation | [model.hpp](source/model.hpp) |
| Currency codes, signs, precision or number parsing | [currency.hpp](source/currency.hpp) |
| SQLite storage, migrations, backup or monthly CSV | [store.hpp](source/store.hpp) |
| Window behaviour, keyboard shortcuts and undo | [app.hpp](source/app.hpp) |
| Entry forms, settings, scheduling or export dialogs | [dialogs.hpp](source/dialogs.hpp) |
| Calendar drawing and annual reports | [paint.hpp](source/paint.hpp), [pages.hpp](source/pages.hpp), [annual.hpp](source/annual.hpp) |
| Interface text, widgets, icons and colours | [i18n.hpp](source/i18n.hpp), [ui.hpp](source/ui.hpp), [theme.hpp](source/theme.hpp) |
| GTK, GLib, Cairo or Pango calls | [linux_api.hpp](source/linux_api.hpp) |
| Per-user installation and removal | [install-menu.sh](install-menu.sh), [uninstall.sh](uninstall.sh) |

### Build from source

Skip this step if you have the prebuilt app. In the repository or the extracted [WorkingHours-1.8-source.zip](https://github.com/Piroronchina/Working_Hours/releases/download/v1.8/WorkingHours-1.8-source.zip) archive, open the directory containing `install-menu.sh`. On Debian 13 you can install the dependencies with the following command.

```sh
sudo apt install g++ libgtk-3-0t64 libsqlite3-0 librsvg2-common util-linux
```

On other distributions, look for a C++17 compiler, a GNU-compatible linker, GTK 3.24 with GDK, GLib/GObject, GdkPixbuf with SVG support, Pango, Cairo and SQLite 3. The [build script](source/build.sh) lists the exact shared library names. Set `CXX` to choose a compiler. Tested on Debian 13 x86-64 with GCC 14.2.

```sh
sh source/build.sh
./WorkingHours
```

### Try the calculation without the desktop app

Save this as `example.cpp` in the repository root. The model can be compiled without linking GTK or SQLite.

```cpp
#include "source/model.hpp"
#include <iostream>

int main() {
    z::Settings rates;
    rates.currency = "PLN";
    rates.rate = 2450;     // 24.50 PLN per hour, in groszy
    rates.mult[2] = z::parseFactor("1.5"); // ×1.5 for the night shift

    const auto day = z::day(2026, 12, 31);
    const auto shift = z::preset(day, 2, rates);
    const auto month = z::monthly({shift}, day);
    const auto& pln = month.groups.at("PLN");

    std::cout << pln.mins << " " << pln.total() << '\n';
}
```

```sh
g++ -std=c++17 example.cpp -o example
./example
```

Expected output is `480 29400`, meaning 480 paid minutes and 29,400 groszy (294.00 PLN) in December.

### Details that matter when changing the code

- Presets are zero-based in C++. The keyboard shortcut `3` maps to preset `2`. Times are minutes since midnight, and `Day` counts calendar days since 1970-01-01. Use `z::check(existing, candidate)` to validate a new entry and catch overlaps.
- `Settings::starts` and `Settings::ends` define times for new entries. `ShiftCycle::slots` holds three distinct preset indices. Only the first `length` positions participate. For example, `z::ShiftCycle{z::monday(day), 2, {0, 2, 1}}` alternates the first and third shifts. `z::cycleForWeek` displays the saved rotation relative to the selected week.
- `shift_defaults` stores the time ranges and rotation. `event_slots` links entries to presets. Hours and rates stay in `events`. Older entries without a preset index retain their original colours.
- `Event::finish` stores the regular end. `Event::overtime` counts extra minutes. Use `endDay()` and `endTime()` for the actual end. Only shifts with overtime have a row in `event_overtime`.
- `mult` and `otMult` hold millionths in memory. `z::parseFactor("1.25")` returns `1250000`. Invalid input returns zero. `z::editableFactor` formats values for the active language. Pay calculations use 128-bit integer intermediates, supported by GCC and Clang on x86-64.
- SQLite keeps the original columns in tenths. When a preset or shift needs a value outside the old list, read `preset_factors` or `event_factors` first. These rows store exact multipliers in millionths and take precedence over the original fields. `Storage` handles both formats. Version 3 of the schema supports overtime. Version 4 protects calendars with custom factors from older builds. Version 5 is active while there are leave entries. After removing the last one, `Storage::save` restores version 4 or 3 according to the remaining data.
- `leave_defaults` stores a method and value for each type. `z::paidLeave(day, z::SickLeave, rates)` and `z::paidLeave(day, z::Vacation, rates)` create entries with a snapshot of the rate, rule and currency. A positive `flat` stores a fixed amount in minor units. Zero selects the multiplier. `Total::leaveAmounts` and `Total::leaveDays` keep the two types separate. `Total::total()` already includes both amounts.
- `z::scheduleLeave(data, settings, kind, begin, end, weekdays, replaceWork)` builds a plan without touching the database. In the `weekdays` mask, bit 0 is Monday and bit 6 is Sunday. Use 31 for Monday to Friday or 127 for the full week. `replaceWork` defaults to false. `App::rotation` previews the plan and requests confirmation if shifts would be replaced. Run `Plan::apply` on a copy of the entries and call `App::commit` once for the whole batch.
- `pay()` rounds the combined pay once. `overtimePay()` returns the difference between this total and rounded regular pay. In `Total`, `otMins` and `otPay` are already included in `mins` and `wages`.
- `Money` is a signed 64-bit integer in the currency’s minor units. Use `z::parseMoney` and `z::editable` for input and output. Precision varies by currency. `Breakdown::groups` holds a separate `Total` for each currency.
- `App::commit` saves the new state in a transaction and keeps one previous state for undo. Theme and language are separate from that history. `Storage::openDB` handles schema upgrades and locks the calendar to one running instance.
- The project declares the C functions it uses in `linux_api.hpp` and `store.hpp`. Check signatures against the library headers when adding a call. The build script links shared libraries by their Linux file names.
- For interface changes, check both languages and both themes, including a 1280 × 800 window. Both translations live together in `i18n.hpp`.
- For storage changes, test opening an older database and reading entries back after saving. When testing the scripts, pass the same absolute temporary `XDG_DATA_HOME` to the installer, app and uninstaller. Exercise the keep, cancel and erase paths with test data.

### Run the tests

```sh
sh source/test.sh
sh source/build.sh
```

[model_test.cpp](source/model_test.cpp) checks bulk leave, daily rates, overtime, conflicts, custom times, all weekly orders, year boundaries, overnight shifts, rounding, currencies, both languages and yearly CSV output. [store_test.cpp](source/store_test.cpp) checks migration, transaction rollback, backups and saved preferences. The tests use temporary directories and run without a graphical session.

To try a development build with a separate calendar, run this from the repository root. The shell prints the temporary data directory so you can find it afterwards.

```sh
demo_data=$(mktemp -d) && printf '%s\n' "$demo_data" && XDG_DATA_HOME="$demo_data" ./WorkingHours
```

[^why]: I vibe-coded this because I was sick of the fucking ads. :)
