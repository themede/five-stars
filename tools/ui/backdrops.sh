#!/bin/bash
# backdrops.sh [newyork|times|village ...] : takes the photographs behind the start screen again,
# out of the game as it is now, into assets/ui/start_<name>.jpg. Look at the load first (cap.ps1 -Show).
cd "$(dirname "$0")/../.." || exit 1
root=$PWD; C="-ultra -nohud -notraffic -shot 4"; export T=${T:-300}
take() { # <name> <flags ...>
  local n=$1; shift
  bash tools/ui/shot.sh back_$n "$@" $C; mkdir -p assets/ui
  powershell -NoProfile -Command "Add-Type -AssemblyName System.Drawing; \$i=[System.Drawing.Image]::FromFile('$(cygpath -m "$root")/build_shot/ui_back_$n/shot000.png'); \$e=New-Object System.Drawing.Imaging.EncoderParameters 1; \$e.Param[0]=New-Object System.Drawing.Imaging.EncoderParameter ([System.Drawing.Imaging.Encoder]::Quality),([long]88); \$c=[System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | ? MimeType -eq 'image/jpeg'; \$i.Save('$(cygpath -m "$root")/assets/ui/start_$n.jpg',\$c,\$e); \$i.Dispose()"
  ls -la assets/ui/start_$n.jpg
}
for n in ${@:-newyork times village}; do case $n in
  newyork) take newyork -newyork -cloudy -cam "1150,14,60,100,80,-60,40@20.5" ;;
  times)   take times -times -rain -cam "3,2.2,-60,-1,20,60,62@21" ;;
  village) take village -village -clear -cam "-2.2,2.0,-80,-10,6,-30,54@17.2" ;;
esac; done
