#!/bin/sh
# Install only for the current desktop user. The database is never touched.
set -eu
umask 077
cd "$(dirname "$0")"
base=${XDG_DATA_HOME:-"$HOME/.local/share"}
case "$base" in
    /*) ;;
    *) base="$HOME/.local/share" ;;
esac
case "$base" in
    *'"'*|*'%'*|*'$'*|*'`'*|*'\'*|*'
'*) printf '%s\n' 'Цей шлях не підходить для ярлика. Запусти WorkingHours напряму.' 'This path cannot be used for a shortcut. Run WorkingHours directly.' >&2; exit 1 ;;
esac
# Retain the desktop entry ID so an upgrade replaces the previous launcher.
dest="$base/zminy/bin"
menu="$base/applications"
mkdir -p "$dest" "$menu"
install -m 755 ./WorkingHours "$dest/WorkingHours"
install -m 644 ./source/working-hours.svg "$dest/working-hours.svg"
cat > "$menu/ua.local.Zminy.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Working Hours
GenericName=Shift calendar
GenericName[uk]=Календар робочих змін
Comment=Track working hours and earnings by currency
Comment[uk]=Облік робочих годин та заробітку за валютами
Exec="$dest/WorkingHours"
Icon=$dest/working-hours.svg
Terminal=false
StartupWMClass=Working-hours
Categories=Office;Calendar;
Keywords=shifts;calendar;pay;wages;salary;Zminy;зміни;календар;зарплата;
EOF
printf '%s\n' 'Додано Working Hours до меню програм.' 'Working Hours is now in the applications menu.'

