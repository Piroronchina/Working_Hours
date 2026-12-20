# Working Hours

**English** · [Українська](README.uk.md)

A Linux desktop calendar for tracking shifts, estimating pay and seeing how much you’re still owed.[^why] It works offline, stores your calendar locally and has no ads or accounts.

**How it was made**  
I described the shift patterns, pay rules and interface I wanted. OpenAI Codex generated the application code and tests using AI. This repository contains the source for **version 1.5**.

## Download and run

[Download Working Hours v1.5 for Linux x86-64](https://github.com/Piroronchina/Working_Hours/releases/tag/v1.5) from GitHub Releases. Choose `WorkingHours-Linux-x86_64.zip` for the ready-to-run app or `WorkingHours-1.5-source.zip` for the source archive.

**Linux x86-64 only. Windows and macOS are not supported.** On Steam Deck, use Desktop Mode. Extract the Linux ZIP, then run these commands from the extracted `WorkingHours` directory:

```sh
chmod +x ./WorkingHours
./WorkingHours
```

The app opens in Ukrainian. To switch to English, click the gear and select **Мова → English → Зберегти**. If you already use Working Hours, back up your calendar before upgrading.

## What it does

- **Log shifts.** Pick a date and press `1`, `2` or `3`. The default times are 06:00–14:00, 14:00–22:00 and 22:00–06:00. Double-click a day for a one-off shift, break or note.
- **Edit presets.** Open **Settings → Shift presets** and set each start and end time, such as 07:00–15:00 or 21:30–05:45. Quick buttons, keyboard shortcuts, the entry form and automatic schedules use the new times. Existing entries keep their hours and pay.
- **Fill a schedule.** Select a date and open **Fill schedule → Shift rotation**. Repeat one shift, alternate any pair or rotate all three. Under the week dates, choose the order, such as 1 → 2 or 1 → 3 → 2. Choosing a shift already in the cycle swaps the two weeks.
- **Continue the rotation.** Choose workdays and a date range of up to 366 days, then click **Add shifts**. The app remembers the cycle and the selected date’s week. Weeks start on Monday and the cycle repeats in both directions across month and year boundaries. Existing workdays and overlapping shifts are skipped. `Ctrl+Z` undoes a whole batch.
- **Track pay.** Set an hourly rate and a multiplier from ×1.0 to ×2.0 for each shift type. Add bonuses and deductions, then mark entries as paid individually or by month and currency.
- **Add overtime.** Open a shift, keep its regular end time and click **Add overtime**. Enter the extra hours, minutes and multiplier. The default is two hours at ×1.5. **Remove** clears only the overtime. The entry counts as one shift with one payment status.
- **Keep currencies separate.** Search 165 currencies and units of account by name, code or symbol. Set a default or override it for one new entry. Changing the default leaves existing entries in their original currency.
- **Review a year.** Compare hours and earnings across months, filter by currency and see paid and outstanding amounts. Export the month’s entries or the annual summary as CSV.
- **Choose the interface.** Switch between Ukrainian and English, or between light and dark themes. Both settings persist across restarts.

## Build and install

The repository includes source code and build scripts. Start in the directory containing `install-menu.sh`. The following steps were tested on **Debian 13, Linux x86-64**, using GCC 14.2.

### 1. Install the dependencies

On Debian 13, install the compiler and libraries if needed.

```sh
sudo apt install g++ libgtk-3-0t64 libsqlite3-0 librsvg2-common
```

On other distributions, look for a C++17 compiler, a GNU-compatible linker, GTK 3 with GDK, GLib/GObject, GdkPixbuf with SVG support, Pango, Cairo and SQLite 3. The [build script](source/build.sh) lists the exact shared library names. Set `CXX` to use a different compiler.

### 2. Build and run

```sh
sh source/build.sh
./WorkingHours
```

Run the app in a graphical desktop session. On Steam Deck, use Desktop Mode. If the build reports a missing library, check the exact name in the linker error. If the app starts without icons, check the GdkPixbuf SVG loader.

**First launch is in Ukrainian.** Click the gear at the top, then choose **Мова → English → Зберегти**. The language changes immediately.

### 3. Add a menu shortcut if you want one

```sh
sh install-menu.sh
```

Run the installer as your regular user after building. It copies the executable and icon into your user data directory and adds **Working Hours** to the applications menu. Run it again after rebuilding to update the installed copy. It reuses the launcher from earlier versions called *Мої зміни*.

## How pay is calculated

**Regular pay = (regular minutes − unpaid break minutes) × hourly rate × regular multiplier ÷ 60.**

**Overtime pay = extra minutes × hourly rate × overtime multiplier ÷ 60.**

The app rounds once per shift to the currency’s smallest unit. A paid break should be entered as zero unpaid minutes. Both multipliers apply independently to the base hourly rate. On a night shift paid at ×1.5, overtime at ×2.0 still pays twice the base rate. Overtime starts immediately after regular hours and can last from 1 minute to 23 hours 59 minutes. Overlap checks include the entire interval.

| Example | Hours | Earnings |
| --- | ---: | ---: |
| 06:00–14:00 at 24.50 PLN/h and 2 hours of overtime at ×1.5 | 10 | 269.50 zł |
| 22:00–06:00 at 24.50 PLN/h, ×1.0 | 8 | 196.00 zł |
| The same shift at ×1.5 | 8 | 294.00 zł |
| The same shift at ×1.5 with a 30-minute unpaid break | 7.5 | 275.63 zł |

A shift that starts on 31 December and ends on 1 January belongs entirely to December. Durations use clock times, so daylight saving changes do not add or subtract an hour.

Monthly and annual totals include scheduled shifts, plus bonuses and minus deductions. A 196 zł shift and a €50 bonus produce two totals. There is no exchange-rate conversion. Marking an entry as paid reduces the outstanding balance without reducing earnings. The app does not calculate taxes or social contributions.

## Data and backups

Back up the calendar before upgrading. After the first overtime save, the calendar requires Working Hours 1.5 or later to prevent older versions from undercounting pay.

Both CSV reports show overtime minutes and pay separately. Hours and wages already include these values. The monthly report also lists the regular end, actual end, regular pay and overtime multiplier.

Press `Ctrl+E` for CSV export or a full SQLite backup. CSV files use UTF-8, semicolons and the selected interface language. Entry dates use `YYYY-MM-DD`. The annual export includes every currency even when the screen is filtered.

The default database is `~/.local/share/zminy/calendar.sqlite3`. When `XDG_DATA_HOME` is an absolute path, the app uses `$XDG_DATA_HOME/zminy/calendar.sqlite3`. The original directory name preserves calendars from earlier versions.

To restore a backup, close the app, keep the current database under another name and copy your backup into the same directory as `calendar.sqlite3`. Backups and exports are unencrypted. Keep them out of public repositories.

## Working with the code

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

### Try the calculation without the desktop app

Save this as `example.cpp` in the repository root. The model can be compiled without linking GTK or SQLite.

```cpp
#include "source/model.hpp"
#include <iostream>

int main() {
    z::Settings rates;
    rates.currency = "PLN";
    rates.rate = 2450;     // 24.50 PLN per hour, in groszy
    rates.mult[2] = 15;    // ×1.5 for the night shift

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
- `shift_defaults` stores the time ranges and rotation. `event_slots` links entries to presets. Hours, rates and multipliers are stored in `events` itself. Older entries without a preset index retain their original colours.
- `Event::finish` stores the regular end. `Event::overtime` counts extra minutes and `otMult` is the multiplier in tenths, so `15` means ×1.5. Use `endDay()` and `endTime()` for the actual end. Only shifts with overtime have a row in `event_overtime`. The first overtime save sets `PRAGMA user_version=3` in the same transaction.
- `pay()` rounds the combined pay once. `overtimePay()` returns the difference between this total and rounded regular pay. In `Total`, `otMins` and `otPay` are already included in `mins` and `wages`.
- `Money` is a signed 64-bit integer in the currency’s minor units. Use `z::parseMoney` and `z::editable` for input and output. Precision varies by currency. `Breakdown::groups` holds a separate `Total` for each currency.
- `App::commit` saves the new state in a transaction and keeps one previous state for undo. Theme and language are separate from that history. `Storage::openDB` handles schema upgrades and locks the calendar to one running instance.
- The project declares the C functions it uses in `linux_api.hpp` and `store.hpp`. Check signatures against the library headers when adding a call. The build script links shared libraries by their Linux file names.

### Run the tests

```sh
sh source/test.sh
```

[model_test.cpp](source/model_test.cpp) checks overtime, conflicts, custom times, all weekly orders, year boundaries, overnight shifts, rounding, currencies, both languages and yearly CSV output. [store_test.cpp](source/store_test.cpp) checks migration, transaction rollback, backups and saved preferences. The tests use temporary directories and run without a graphical session.

To try a development build with a separate calendar, run this from the repository root. The shell prints the temporary data directory so you can find it afterwards.

```sh
demo_data=$(mktemp -d) && printf '%s\n' "$demo_data" && XDG_DATA_HOME="$demo_data" ./WorkingHours
```

[^why]: I vibe-coded this because I was sick of the fucking ads. :)
