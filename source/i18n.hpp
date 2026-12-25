#pragma once
#include <string>
#include <array>

namespace z {
inline constexpr char appName[]="Working Hours";
enum class Language { Ukrainian, English };
// The UI language is a preference independent of the desktop locale,
// the theme, and all stored amounts and dates.
inline Language language=Language::Ukrainian;
inline bool isEnglish(){return language==Language::English;}
inline const char* decimalPoint(){return isEnglish()?".":",";}
inline const char* dateSeparator(){return isEnglish()?"/":".";}

struct Phrase {
    const char* uk;
    const char* en;
    const char* operator()()const{return isEnglish()?en:uk;}
};
template<std::size_t N> struct Terms {
    std::array<std::string,N> uk,en;
    const auto& active()const{return isEnglish()?en:uk;}
    const auto& operator[](std::size_t i)const{return active()[i];}
    auto begin()const{return active().begin();}
    auto end()const{return active().end();}
};
inline const Terms<12> months{
    {"Січень","Лютий","Березень","Квітень","Травень","Червень","Липень","Серпень","Вересень","Жовтень","Листопад","Грудень"},
    {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"}
};
inline const Terms<12> genMonth{
    {"січня","лютого","березня","квітня","травня","червня","липня","серпня","вересня","жовтня","листопада","грудня"},
    {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"}
};
inline const Terms<7> week{
    {"Понеділок","Вівторок","Середа","Четвер","П’ятниця","Субота","Неділя"},
    {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"}
};
inline const Terms<7> dow{
    {"Пн","Вт","Ср","Чт","Пт","Сб","Нд"},
    {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"}
};
inline const Terms<5> kindNames{
    {"Зміна","Бонус","Утримання","Лікарняний","Відпустка"},
    {"Shift","Bonus","Deduction","Sick leave","Vacation"}
};
inline const Terms<3> presetNames{
    {"Ранкова","Денна","Нічна"},
    {"Morning", "Afternoon", "Night"}
};

namespace msg {
inline constexpr Phrase dayUnit{" дн."," d"};
inline constexpr Phrase leaveSettings{"Лікарняний і відпустка","Sick leave & vacation"};
inline constexpr Phrase fixedDaily{"Стала сума","Fixed amount"};
inline constexpr Phrase multiplierMode{"Коефіцієнт","Multiplier"};
inline constexpr Phrase perDay{"За день","Daily pay"};
inline constexpr Phrase baseForLeave{"База для коефіцієнта","Base for the multiplier"};
inline constexpr Phrase leaveRateNeeded{"Задай ставку в цій валюті або вибери сталу суму.","Set an hourly rate in this currency or use a fixed amount."};
inline constexpr Phrase leaveIntro{"Коефіцієнт застосовується до базової ставки за 8 годин.","The multiplier applies to 8 hours at the base rate."};
inline constexpr Phrase leaveHint{"Ці виплати не додають відпрацьованих годин або змін.","These payments do not add worked hours or shifts."};
inline constexpr Phrase occupiedDay{"На цю дату вже є зміна, лікарняний або відпустка.","This day already has a shift or paid leave."};
inline constexpr Phrase replaceDay{"Замінити запис за ","Replace the entry for "};
inline constexpr Phrase replaceShifts{"Замінити всі зміни за ","Replace all shifts for "};
inline constexpr Phrase replace{"Замінити","Replace"};
inline constexpr Phrase beforeLeave{"Зараз   ","Current   "};
inline constexpr Phrase afterLeave{"Буде   ","New   "};
inline constexpr Phrase replaceInfo{"Новий запис буде без позначки виплати.\nБонуси й утримання залишаться. Скасувати заміну можна через Ctrl+Z.","The new entry will be marked unpaid.\nBonuses and deductions will stay. Press Ctrl+Z to undo the replacement."};
inline constexpr Phrase sickPay{"Лікарняні","Sick pay"};
inline constexpr Phrase vacationPay{"Відпускні","Vacation pay"};
inline constexpr Phrase leaveOne{"1 день","1 day"};
inline constexpr Phrase smallSick{"Лікарн.","Sick"};
inline constexpr Phrase smallVacation{"Відп.","Vacation"};


inline constexpr Phrase undo{"Скасувати","Undo"};
inline constexpr Phrase language{"Мова","Language"};
inline constexpr Phrase languageError{"Не вдалося зберегти мову.\n","Could not save your language preference.\n"};
inline constexpr Phrase atDate{" "," on "};
inline constexpr Phrase dateTip{"ДД.ММ.РРРР","DD/MM/YYYY"};

inline constexpr Phrase hourUnit{" год"," h"};
inline constexpr Phrase minuteUnit{" хв"," min"};
inline constexpr Phrase shiftSuffix{" зміна"," shift"};
inline constexpr Phrase dateFormat{"Вкажи дату у форматі ДД.ММ.РРРР.","Enter a date in DD/MM/YYYY format."};
inline constexpr Phrase unknownCurrency{"Невідома валюта.","Unknown currency."};
inline constexpr Phrase longNote{"Скороти примітку.","Please shorten the note."};
inline constexpr Phrase timeFormat{"Вкажи час у форматі ГГ:ХХ, наприклад 06:30.","Enter a time in HH:MM format, e.g. 06:30."};
inline constexpr Phrase sameTime{"Початок та кінець зміни мають відрізнятися.","The shift must start and end at different times."};
inline constexpr Phrase longBreak{"Перерва має бути коротшою за зміну.","The break must be shorter than the shift."};
inline constexpr Phrase invalidMultiplier{"Множник має бути більшим за 0. До 6 знаків після коми.","Enter a positive multiplier with up to 6 decimal places."};
inline constexpr Phrase factorTooLarge{"Завеликий множник для цієї ставки.","This multiplier is too large for the hourly rate."};
inline constexpr Phrase factorHint{"Введи множник, наприклад 1,25 або 2.5","Enter a multiplier, for example 1.25 or 2,5"};
inline constexpr Phrase badOvertime{"Вкажи від 1 хв до 23 год 59 хв надурочної роботи.","Enter between 1 minute and 23 h 59 min of overtime."};
inline constexpr Phrase overtime{"Надурочні","Overtime"};
inline constexpr Phrase addOvertime{"Додати надурочні","Add overtime"};
inline constexpr Phrase removeOvertime{"Прибрати","Remove"};
inline constexpr Phrase removeOvertimeHint{"Прибрати тільки надурочні години","Remove only the overtime"};
inline constexpr Phrase overtimeHint{"Надурочні починаються одразу після основної зміни.","Overtime starts when the regular shift ends."};
inline constexpr Phrase overtimeHours{"Години надурочної роботи (0–23)","Overtime hours (0–23)"};
inline constexpr Phrase overtimeMinutes{"Хвилини надурочної роботи (0–59)","Overtime minutes (0–59)"};
inline constexpr Phrase overtimeMultiplier{"Множник для надурочних від базової ставки за годину","Overtime multiplier applied to the base hourly rate"};
inline constexpr Phrase regularEnd{"Плановий кінець","Regular end"};
inline constexpr Phrase regularPay{"Основні години","Regular"};
inline constexpr Phrase regularBreak{"Перерва має бути коротшою за основну зміну.","The break must be shorter than the regular shift."};
inline constexpr Phrase overtimeIncluded{"З них надурочні","Overtime included"};
inline constexpr Phrase overlap{"Є перетин зі зміною ","This overlaps with the shift on "};
inline constexpr Phrase mixedTotal{"Різні валюти в одному підсумку","Cannot add different currencies together"};
inline constexpr Phrase separateTotals{"Потрібні окремі підсумки за валютами","Each currency requires its own total"};
inline constexpr Phrase yearCsv{"Рік;Місяць;Валюта;Знак;Змін;Години;Хвилини понад повні години;За зміни;Бонуси;Утримання;Заробіток;Виплачено;До виплати;З них надурочні (хв);Оплата надурочних;Дні лікарняного;Лікарняні;Дні відпустки;Відпускні\r\n","Year;Month;Currency;Symbol;Shifts;Hours;Remaining minutes;Shift pay;Bonuses;Deductions;Earnings;Paid;Outstanding;Overtime minutes;Overtime pay;Sick days;Sick pay;Vacation days;Vacation pay\r\n"};
inline constexpr Phrase total{"Усього","Total"};
inline constexpr Phrase checkSchedule{"Перевір дати й параметри графіка.","Check the date range and schedule settings."};

inline constexpr Phrase positiveAmount{"  ·  Введи суму більшу за нуль, наприклад ","  ·  Enter a positive amount, e.g. "};
inline constexpr Phrase wholeAmount{"  ·  Введи ціле число, більше за нуль.","  ·  Enter a positive whole number."};
inline constexpr Phrase missingHome{"Не вдалося знайти домашню теку.","Could not find your home folder."};
inline constexpr Phrase dataFolderError{"Не вдалося створити теку для даних.\n","Could not create the data folder.\n"};
inline constexpr Phrase folderAccessError{"Немає доступу до теки\n","Cannot access this folder\n"};
inline constexpr Phrase alreadyOpen{"Календар Working Hours уже відкрито. Перейди до його вікна.","Working Hours is already open. Switch to its window."};
inline constexpr Phrase openError{"Не вдалося відкрити файл\n","Could not open this file\n"};
inline constexpr Phrase newerVersion{"Для цього календаря потрібна новіша версія програми.","This calendar requires a newer version of Working Hours."};
inline constexpr Phrase badSettings{"Помилка в налаштуваннях календаря.","The calendar settings are invalid."};
inline constexpr Phrase badType{"Невідомий тип запису в календарі.","Unknown entry type in this calendar."};
inline constexpr Phrase badEntry{"Некоректний запис у файлі\n","Invalid entry in this file\n"};
inline constexpr Phrase currencyLocked{"Валюту наявного запису змінити не можна.","You cannot change the currency of a saved entry."};
inline constexpr Phrase backupExists{"Вибери нове ім’я для резервної копії.","Choose a new file name for the backup."};
inline constexpr Phrase monthCsv{"Дата;Тип;Валюта;Знак;Початок;Дата завершення;Кінець;Перерва (хв);Оплачувані хвилини;Ставка за годину;Множник;Сума;Виплачено;Примітка;Кінець основної зміни;Основна оплата;Надурочні (хв);Множник надурочних;Оплата надурочних\r\n","Date;Type;Currency;Symbol;Start;End date;End;Break (min);Paid minutes;Hourly rate;Multiplier;Amount;Paid;Note;Regular end;Regular pay;Overtime minutes;Overtime multiplier;Overtime pay\r\n"};
inline constexpr Phrase yes{"Так","Yes"};
inline constexpr Phrase no{"Ні","No"};
inline constexpr Phrase createError{"Не вдалося створити файл. Спробуй інше ім’я або теку.","Could not create the file. Try another name or folder."};
inline constexpr Phrase writeError{"Не вдалося записати файл.","Could not write to the file."};

inline constexpr Phrase ok{"Гаразд","OK"};
inline constexpr Phrase cancel{"Скасувати","Cancel"};
inline constexpr Phrase save{"Зберегти","Save"};
inline constexpr Phrase saveError{"Зміни не збережено.\n","Could not save your changes.\n"};
inline constexpr Phrase calendar{"Календар","Calendar"};
inline constexpr Phrase calendarHelp{"Робочі зміни  ·  Ctrl+Tab","Work shifts  ·  Ctrl+Tab"};
inline constexpr Phrase analytics{"Аналітика","Analytics"};
inline constexpr Phrase analyticsHelp{"Річні показники  ·  Ctrl+Tab","Annual summary  ·  Ctrl+Tab"};
inline constexpr Phrase undoHelp{"Скасувати останню дію  ·  Ctrl+Z","Undo the last action  ·  Ctrl+Z"};
inline constexpr Phrase schedule{"Заповнити графік","Fill schedule"};
inline constexpr Phrase scheduleHelp{"Заповнити зміни, лікарняний або відпустку за період","Fill a date range with shifts, sick leave or vacation"};
inline constexpr Phrase exportHelp{"Експорт та резервна копія  ·  Ctrl+E","Export and back up  ·  Ctrl+E"};
inline constexpr Phrase settingsHelp{"Налаштування · Зміни, лікарняний, відпустка, тема й мова","Settings · Shifts, paid leave, theme and language"};
inline constexpr Phrase newEntry{"Додати запис","Add entry"};
inline constexpr Phrase newEntryHelp{"Додати запис  ·  Ctrl+N","Add entry  ·  Ctrl+N"};
inline constexpr Phrase exportYear{"Експорт за рік","Export year"};
inline constexpr Phrase yearExportHelp{"Зберегти таблицю за вибраний рік  ·  Ctrl+E","Save the report for the selected year  ·  Ctrl+E"};
inline constexpr Phrase goToMonth{"Перейти до місяця","Go to month"};
inline constexpr Phrase today{"Сьогодні","Today"};
inline constexpr Phrase todayHelp{"Повернутися до сьогоднішньої дати  ·  Home","Go to today  ·  Home"};
inline constexpr Phrase lastMonth{"Попередній місяць  ·  Page Up","Previous month  ·  Page Up"};
inline constexpr Phrase nextMonth{"Наступний місяць  ·  Page Down","Next month  ·  Page Down"};
inline constexpr Phrase bonus{"Бонус","Bonus"};
inline constexpr Phrase paidLegend{"✓   Виплачено","✓   Paid"};
inline constexpr Phrase paidHelp{"Усі записи за цей день оплачені","All entries for this day are paid"};
inline constexpr Phrase markPaid{"Позначити виплату","Mark as paid"};
inline constexpr Phrase monthPaidHelp{"Змінити статус виплати за весь місяць","Change payment status for the entire month"};
inline constexpr Phrase lastDay{"Попередній день","Previous day"};
inline constexpr Phrase nextDay{"Наступний день","Next day"};
inline constexpr Phrase quickShift{"Швидке додавання","Quick add"};
inline constexpr Phrase rate{"Ставка","Rate"};
inline constexpr Phrase rateHelp{"Змінити години, ставку та множники","Change shift times, hourly rate and multipliers"};
inline constexpr Phrase addBonus{"Додати бонус","Add bonus"};
inline constexpr Phrase bonusHelp{"Бонус без робочих годин","Add a bonus without working hours"};

inline constexpr Phrase paidAmount{"Виплачено  ","Paid  "};
inline constexpr Phrase dueAmount{"До виплати  ","Due  "};
inline constexpr Phrase paidPart{"  ·  Виплачено ","  ·  Paid "};
inline constexpr Phrase duePart{"  ·  Залишок ","  ·  Due "};
inline constexpr Phrase noEarnings{"Ще немає нарахувань","No earnings yet"};
inline constexpr Phrase of{" з "," of "};
inline constexpr Phrase payments{"Виплати за валютами","Payments by currency"};
inline constexpr Phrase markUnpaid{"Зняти позначку","Mark as unpaid"};
inline constexpr Phrase paymentsHelp{"Позначити виплату за окремою валютою","Change payment status for one currency"};
inline constexpr Phrase todayPart{"  ·  Сьогодні","  ·  Today"};
inline constexpr Phrase selectedDay{"Вибраний день","Selected day"};
inline constexpr Phrase perHour{"/год","/h"};
inline constexpr Phrase keyHint{"  ·  клавіша ","  ·  Key "};
inline constexpr Phrase noEntries{"На цей день записів немає","No entries for this day"};
inline constexpr Phrase paid{"Виплачено","Paid"};
inline constexpr Phrase unpaid{"Не виплачено","Unpaid"};
inline constexpr Phrase editHelp{"Змінити або видалити запис\n","Edit or delete this entry\n"};
inline constexpr Phrase rateSuffix{"/год · ","/h · "};
inline constexpr Phrase go{"Перейти","Go"};
inline constexpr Phrase month{"Місяць","Month"};
inline constexpr Phrase year{"Рік","Year"};
inline constexpr Phrase yearRange{"Рік має бути в межах 1900–2200.","Enter a year from 1900 to 2200."};
inline constexpr Phrase mark{"Позначити","Mark as paid"};
inline constexpr Phrase dueLine{"\nДо виплати  ","\nDue  "};
inline constexpr Phrase onlyCurrency{"Зміниться статус лише записів у ","This only affects entries in "};
inline constexpr Phrase payAll{"Позначити всі записи як виплачені?\nЗалишок за місяць  ","Mark all entries as paid?\nAmount due this month  "};
inline constexpr Phrase clearAll{"Зняти позначку виплати з усіх записів місяця?","Mark all entries for this month as unpaid?"};
inline constexpr Phrase clearPaid{"Зняти","Mark as unpaid"};
inline constexpr Phrase currencies{" вал."," currencies"};

inline constexpr Phrase monthEarnings{"Заробіток за місяць","Monthly earnings"};
inline constexpr Phrase wagesAmount{"За зміни  ","Shift pay  "};
inline constexpr Phrase shifts{"Змін","Shifts"};
inline constexpr Phrase hours{"Години","Hours"};
inline constexpr Phrase pickCurrency{"Вибрати валюту","Choose currency"};

inline constexpr Phrase select{"Вибрати","Select"};
inline constexpr Phrase currencySearch{"Назва, код або знак  ·  гривня, EUR, $","Name, code or symbol  ·  euro, USD, $"};
inline constexpr Phrase noMatch{"Збігів немає","No matches"};
inline constexpr Phrase tryAgain{"Спробуй іншу назву або код.","Try another name or code."};
inline constexpr Phrase found{"     ·     Знайдено ","     ·     Matches  "};
inline constexpr Phrase fixedCurrency{"Валюта збереженого запису зафіксована.","The currency is locked for saved entries."};
inline constexpr Phrase changeHint{"  ·  Натисни, щоб змінити","  ·  Click to change"};
inline constexpr Phrase editEntry{"Редагувати запис","Edit entry"};
inline constexpr Phrase add{"Додати","Add"};
inline constexpr Phrase workShift{"Робоча зміна","Work shift"};
inline constexpr Phrase deduction{"Утримання","Deduction"};
inline constexpr Phrase entryType{"Тип запису","Entry type"};
inline constexpr Phrase date{"Дата","Date"};
inline constexpr Phrase currency{"Валюта","Currency"};
inline constexpr Phrase start{"Початок","Start"};
inline constexpr Phrase end{"Кінець","End"};
inline constexpr Phrase breakMinutes{"Перерва, хв","Break (min)"};
inline constexpr Phrase breakHelp{"Неоплачувана перерва. Якщо її оплачують, залиш 0.","Unpaid break. Enter 0 for a paid break."};
inline constexpr Phrase hourlyRate{"Ставка за годину","Hourly rate"};
inline constexpr Phrase shiftMultiplier{"Множник за зміну","Shift multiplier"};
inline constexpr Phrase amount{"Сума","Amount"};
inline constexpr Phrase optional{"Необов’язково","Optional"};
inline constexpr Phrase note{"Примітка","Note"};
inline constexpr Phrase remove{"Видалити","Delete"};
inline constexpr Phrase removeHelp{"Видалити цей запис","Delete this entry"};
inline constexpr Phrase enterAmount{"Вкажи суму в ","Enter the amount in "};
inline constexpr Phrase noTimeChange{". Робочі години не зміняться.",". Work hours stay the same."};
inline constexpr Phrase checkEntry{"Перевір дані запису","Check the entry details"};
inline constexpr Phrase until{"До ","Ends at "};
inline constexpr Phrase creditedOn{". Усі години за ",". All hours are logged on "};
inline constexpr Phrase breakNote{"Перерва не оплачується. Для оплачуваної вкажи 0.","Enter 0 if your break is paid."};
inline constexpr Phrase unchangedHours{"Робочі години не зміняться.","This does not affect work hours."};
inline constexpr Phrase deleteEntry{"Видалити запис за ","Delete the entry for "};
inline constexpr Phrase forAmount{" на "," worth "};
inline constexpr Phrase settings{"Налаштування","Settings"};

inline constexpr Phrase newOnly{"Ставка й шаблони діють лише для нових записів.","Pay and preset changes apply only to new entries."};
inline constexpr Phrase presets{"Шаблони змін","Shift presets"};
inline constexpr Phrase standardTimes{"Стандартні години","Reset times"};
inline constexpr Phrase presetLabel{"Зміна","Shift"};
inline constexpr Phrase coefficient{"Множник","Multiplier"};
inline constexpr Phrase perShift{"За зміну","Shift pay"};
inline constexpr Phrase overnight{"Позначка +1 означає, що зміна закінчується наступного дня.","+1 means the shift ends on the following day."};
inline constexpr Phrase timeHint{"Час у форматі 07:30 або 7. Можна вказати хвилини.","Enter 07:30 or 7. Minutes are optional."};
inline constexpr Phrase theme{"Тема оформлення","Theme"};
inline constexpr Phrase light{"Світла","Light"};
inline constexpr Phrase dark{"Темна","Dark"};
inline constexpr Phrase presetHelp{"Ці години використовують швидкі кнопки й автозаповнення.","Quick shifts and automatic schedules use these hours."};
inline constexpr Phrase addShifts{"Додати зміни","Add shifts"};
inline constexpr Phrase shiftTab{"Зміни","Shifts"};
inline constexpr Phrase addSick{"Додати лікарняний","Add sick leave"};
inline constexpr Phrase addVacation{"Додати відпустку","Add vacation"};
inline constexpr Phrase sickDays{"Днів лікарняного  ","Sick days  "};
inline constexpr Phrase vacationDays{"Днів відпустки  ","Vacation days  "};
inline constexpr Phrase replaceWork{"Замінити зміни у вибрані дні","Replace shifts on selected days"};
inline constexpr Phrase workDays{"Днів зі змінами  ","Days with shifts  "};
inline constexpr Phrase leaveSkipInfo{"Дні з лікарняним або відпусткою пропускаємо.\nБонуси й утримання залишаються.","Days with sick leave or vacation are skipped.\nBonuses and deductions are kept."};
inline constexpr Phrase confirmWork{"Замінити зміни у вибрані дні?","Replace shifts on the selected days?"};
inline constexpr Phrase removeShifts{"Змін до заміни  ","Shifts to replace  "};
inline constexpr Phrase paidShifts{"З них виплачено  ","Already paid  "};
inline constexpr Phrase bulkLeaveInfo{"Нові записи будуть без позначки виплати.\nCtrl+Z скасує все заповнення.","New entries will be marked unpaid.\nPress Ctrl+Z to undo the entire fill."};
inline constexpr Phrase noMatchingDays{"У цьому періоді немає вибраних днів тижня.","The selected weekdays do not occur in this date range."};
inline constexpr Phrase from{"Від","From"};
inline constexpr Phrase through{"До включно","To (inclusive)"};
inline constexpr Phrase threeShifts{"Три зміни","Three shifts"};
inline constexpr Phrase twoShifts{"Дві зміни","Two shifts"};
inline constexpr Phrase oneShift{"Одна зміна","One shift"};
inline constexpr Phrase shiftPattern{"Чергування змін","Shift rotation"};
inline constexpr Phrase weeklyOrder{"Порядок за тижнями","Weekly order"};
inline constexpr Phrase cycleHelp{"Відлік іде від вибраного в календарі тижня в обидва боки.","The cycle repeats in both directions from the week selected in the calendar."};
inline constexpr Phrase swapHint{"Вибери зміну для цього тижня. Якщо вона вже є в циклі, зміни поміняються місцями.","Choose a shift for this week. Selecting a shift already in use swaps the two weeks."};
inline constexpr Phrase weekly{"Щотижня","Every week"};
inline constexpr Phrase weekdays{"Дні тижня","Days of the week"};
inline constexpr Phrase skipInfo{"Пропускаємо дні зі змінами, лікарняними чи відпусткою\nта години, що перетинаються. Бонуси зберігаються.","Days with work, sick leave or vacation are skipped, as are\noverlapping shifts. Bonuses are kept."};
inline constexpr Phrase checkSettings{"Перевір параметри графіка","Check the schedule settings"};
inline constexpr Phrase maxPeriod{"Вкажи дати від першого до останнього дня (до 366 днів).","Choose a date range of up to 366 days."};
inline constexpr Phrase chooseDay{"Вибери хоча б один день тижня.","Select at least one day of the week."};
inline constexpr Phrase newShifts{"Нових змін  ","New shifts  "};
inline constexpr Phrase skipped{"Пропущено через збіги  ","Skipped due to conflicts  "};
inline constexpr Phrase exportData{"Експорт даних","Export data"};

inline constexpr Phrase chooseFile{"Вибрати файл","Choose file"};
inline constexpr Phrase monthExport{"Таблиця CSV  ·  ","Monthly CSV  ·  "};
inline constexpr Phrase annualExport{"Річна аналітика CSV  ·  ","Annual CSV  ·  "};
inline constexpr Phrase backup{"Резервна копія  ·  весь календар","Backup  ·  Full calendar"};
inline constexpr Phrase csvHint{"Усі записи за місяць, валюти, ставки та суми.\nДля відкриття у LibreOffice Calc або Excel.","All entries, currencies, rates and amounts for the month.\nOpen in LibreOffice Calc or Excel."};
inline constexpr Phrase annualHint{"Усі 12 місяців та підсумок за ","All 12 months and yearly totals for "};
inline constexpr Phrase allCurrenciesHint{" рік.\nУсі валюти окремо, незалежно від фільтра.",".\nAll currencies are included, regardless of the filter."};
inline constexpr Phrase backupHint{"Копія бази SQLite за всі місяці разом з усіма\nзаписами й налаштуваннями.","A complete SQLite backup with all your entries\nand settings."};
inline constexpr Phrase localData{"Дані зберігаються на цьому комп’ютері","Data is stored on this computer"};
inline constexpr Phrase saveNew{"Зберегти новий файл","Save a new file"};
inline constexpr Phrase saved{"Файл збережено.\n","File saved.\n"};
inline constexpr Phrase yearEarnings{"Заробіток за рік","Annual earnings"};

inline constexpr Phrase workHours{"Час роботи","Hours worked"};
inline constexpr Phrase outstanding{"До виплати","Outstanding"};
inline constexpr Phrase wages{"За зміни","Shift pay"};
inline constexpr Phrase bonuses{"Бонуси","Bonuses"};
inline constexpr Phrase deducted{"Утримано","Deductions"};
inline constexpr Phrase sum{"Разом","Total"};
inline constexpr Phrase earnings{"Заробіток","Earnings"};
inline constexpr Phrase yearTotal{"За рік","Year total"};
inline constexpr Phrase useLight{"Увімкнути світлу тему  ·  Ctrl+T","Switch to light theme  ·  Ctrl+T"};

inline constexpr Phrase useDark{"Увімкнути темну тему  ·  Ctrl+T","Switch to dark theme  ·  Ctrl+T"};
inline constexpr Phrase themeError{"Не вдалося зберегти тему.\n","Could not save the theme.\n"};
inline constexpr Phrase chooseYear{"Вибрати рік","Choose year"};
inline constexpr Phrase yearsWithData{"Роки із записами","Years with entries"};
inline constexpr Phrase pickYear{"Вибери рік зі списку","Choose a year from the list"};
inline constexpr Phrase dueHover{"   ·   До виплати  ","   ·   Due  "};
inline constexpr Phrase noData{"   ·   Немає записів","   ·   No entries"};
inline constexpr Phrase openMonth{"   ·   Натисни, щоб відкрити місяць","   ·   Click to open this month"};
inline constexpr Phrase openMonthHint{"Натисни на місяць, щоб відкрити його в календарі.","Click a month to open it in the calendar."};
inline constexpr Phrase emptyYear{"За цей рік записів немає. Натисни на місяць, щоб додати зміну.","No entries for this year. Click a month to add a shift."};
inline constexpr Phrase currencyScale{"Окрема шкала для кожної валюти","Separate scale for each currency"};
inline constexpr Phrase includesPlanned{"Включено заплановані зміни","Includes scheduled shifts"};
inline constexpr Phrase allCurrencies{"Усі валюти","All currencies"};
inline constexpr Phrase yearSuffix{" рік",""};
inline constexpr Phrase yearHelp{"Ввести рік або вибрати зі списку","Enter a year or choose one from the list"};
inline constexpr Phrase prevYear{"Попередній рік  ·  Page Up","Previous year  ·  Page Up"};
inline constexpr Phrase nextYear{"Наступний рік  ·  Page Down","Next year  ·  Page Down"};
inline constexpr Phrase thisYear{"Поточний рік","This year"};
inline constexpr Phrase thisYearHelp{"Повернутися до поточного року  ·  Home","Go to the current year  ·  Home"};
} // namespace msg
} // namespace z
