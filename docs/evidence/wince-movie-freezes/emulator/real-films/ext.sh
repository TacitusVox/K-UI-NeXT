#!/bin/bash
# ext.sh NAME : extract one disc (chdman checks every block's CRC while it reads)
mkdir -p /tmp/disc/$1 && cd /tmp/disc/$1 && chdman extractcd -i ../$1.chd -o disc.gdi > ../$1.ext 2>&1; echo "extract $1 $?" >> ../done
