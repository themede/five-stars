#!/bin/bash
# tools/people_look/go.sh <name> <views> : rebuild what changed (recipe, viewer), export, photograph.
cd "$(dirname "$0")/../.."; mkdir -p build_people
if [ -n "$LIBS" ]; then cmd //c ".\\forge\\build.bat libs" > build_people/libs.log 2>&1 || grep -aE "error" build_people/libs.log | head; fi
( cmd //c ".\\forge\\build.bat citizen" > build_people/citizen.log 2>&1; grep -aE "error" build_people/citizen.log | head -5 ) &
[ -n "$VIEW$LIBS" ] && ( cmd //c ".\\tools\\people_look\\build_view.bat" > build_people/view.log 2>&1; grep -aE "error" build_people/view.log | head -5 ) &
wait; grep -qaE " error |fatal error" build_people/citizen.log && exit 1
tools/people_look/look.sh "$1" export "$2"
