#!/bin/bash
###############################################################################
# This script renames folders
#
# ${1} - 1 to add suffix, 0 to remove suffix
# ${2} - directory
###############################################################################

if [ "$1" = "1" ]; then
  for d in $(ls -d ${2}/*/)
  do
    dd=${d::-1}
    mv $dd "${dd}.1"
  done
else
  for d in $(ls -d ${2}/*.1/)
  do
    dd=${d::-3}
    mv ${d::-1} $dd
  done
fi
  

