#!/bin/sh
# Undo install-menu.sh for this user. Keep the calendar unless explicitly erased.
set -eu
umask 077

say() { printf '%s\n' "$1" "$2"; }
stop() { say "$1" "$2" >&2; exit 1; }
cancel() { say 'Скасовано. Нічого не змінено.' 'Cancelled. Nothing has changed.'; exit 0; }

# Match install-menu.sh and z::folder(), even for a relative XDG_DATA_HOME.
case ${XDG_DATA_HOME:-} in
    /*) base=$XDG_DATA_HOME ;;
    *)
        case ${HOME:-} in
            /*) base=$HOME/.local/share ;;
            *) stop 'Не вдалося визначити домашню теку.' 'Cannot find the home directory.' ;;
        esac ;;
esac
case "$base/" in
    //|*/../*) stop 'Перевір шлях до даних.' 'Check the data directory path.' ;;
esac

data=$base/zminy
bin=$data/bin
menu=$base/applications
app=$bin/WorkingHours
icon=$bin/working-hours.svg
launcher=$menu/ua.local.Zminy.desktop
db=$data/calendar.sqlite3
lock=$data/calendar.lock

# Never follow a redirected application directory or open a special file as a lock.
for dir in "$data" "$bin" "$menu"; do
    if [ -L "$dir" ] || { [ -e "$dir" ] && [ ! -d "$dir" ]; }; then
        stop "Перевір теку $dir" "Check directory $dir"
    fi
done
installed=no
calendar=no
for path in "$app" "$icon" "$launcher" "$db" "$db-journal" "$db-wal" "$db-shm" "$lock"; do
    if [ -L "$path" ] || { [ -e "$path" ] && [ ! -f "$path" ]; }; then
        stop "Перевір файл $path" "Check file $path"
    fi
    [ -f "$path" ] || continue
    case "$path" in
        "$app"|"$icon"|"$launcher") installed=yes ;;
        "$lock") ;;
        *) calendar=yes ;;
    esac
done

if [ "$installed" = no ] && [ "$calendar" = no ]; then
    say 'Не знайдено встановленої програми чи календаря.' 'No installed copy or calendar found.'
    exit 0
fi
printf 'Working Hours · %s\n' "$data"
if [ "$installed" = yes ]; then
    say 'Скрипт видалить встановлену програму, іконку та ярлик.' \
        'This removes the installed app, icon and menu shortcut.'
else
    say 'Знайдено лише дані календаря. Встановленої копії немає.' \
        'Only calendar data was found. There is no installed copy.'
fi
say 'Розпакована тека й резервні копії залишаться.' 'The extracted folder and backups will stay.'

# Read all answers before removing anything. EOF or an unknown answer cancels.
ask() {
    printf '> '
    IFS= read -r answer || cancel
}
erase=no
if [ "$calendar" = yes ]; then
    printf '\n%s\n' "$db"
    say 'Залишити базу даних із записами та налаштуваннями? [Т/н]  q — скасувати' \
        'Keep the database with all entries and settings? [Y/n]  q to cancel'
    ask
    case "$answer" in
        ''|[Yy]|[Yy][Ee][Ss]|т|Т|так|Так|ТАК) ;;
        [Nn]|[Nn][Oo]|н|Н|ні|Ні|НІ)
            say 'Щоб назавжди видалити календар і налаштування, введи ВИДАЛИТИ або DELETE.' \
                'Type DELETE to permanently erase your calendar and settings.'
            ask
            case "$answer" in
                DELETE|ВИДАЛИТИ) erase=yes ;;
                *) cancel ;;
            esac ;;
        *) cancel ;;
    esac
    if [ "$installed" = no ] && [ "$erase" = no ]; then
        say 'Календар збережено.' 'Calendar kept.'
        exit 0
    fi
else
    say 'Бази немає. Видалити програму? [т/Н]' 'No database found. Uninstall the app? [y/N]'
    ask
    case "$answer" in
        [Yy]|[Yy][Ee][Ss]|т|Т|так|Так|ТАК) ;;
        *) cancel ;;
    esac
fi

# Hold the same advisory lock as Storage::openDB, including during removal.
if [ -d "$data" ]; then
    command -v flock >/dev/null 2>&1 || stop \
        'Для перевірки календаря потрібна утиліта flock (util-linux).' \
        'Checking the calendar requires flock (util-linux).'
    exec 9>>"$lock"
    flock -n 9 || stop 'Закрий Working Hours і спробуй ще раз.' 'Close Working Hours and try again.'
fi

if [ "$installed" = yes ]; then
    rm -f -- "$launcher" "$app" "$icon"
    rmdir -- "$bin" 2>/dev/null || :
    say 'Встановлену копію Working Hours видалено.' 'Working Hours has been uninstalled.'
fi
if [ "$erase" = yes ]; then
    rm -f -- "$db" "$db-journal" "$db-wal" "$db-shm"
    say 'Календар і налаштування видалено.' 'Calendar and settings erased.'
elif [ "$calendar" = yes ]; then
    say 'Календар збережено. Після встановлення програма знову відкриє його.' \
        'Calendar kept. It will reopen after reinstallation.'
fi
if [ "$erase" = yes ] || [ "$calendar" = no ]; then
    rm -f -- "$lock"
    rmdir -- "$data" 2>/dev/null || :
fi
