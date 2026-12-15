# SPDX-License-Identifier: GPL-3.0-only
# Copy one game file to stdout (the model reads it from a pipe).
import sys
sys.stdout.buffer.write(open(sys.argv[1],'rb').read())
