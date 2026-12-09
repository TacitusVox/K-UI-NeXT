#!/bin/bash
# Measurement-only stand-in for git in a source export (see build.sh). Answers
# "rev-parse HEAD" with $KUI_SHIM_REV and "status --porcelain" with nothing; refuses the rest.
case "$1 $2" in
  "rev-parse HEAD") echo "${KUI_SHIM_REV:?set KUI_SHIM_REV to the exported revision}" ;;
  "status --porcelain") ;;
  *) echo "git-shim: unsupported: $*" >&2; exit 1 ;;
esac
