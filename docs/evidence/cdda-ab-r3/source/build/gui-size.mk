# Keep the full GUI within the bootstrap memory limit on the private CDDA kits.
# Use after -f Makefile.dc, from a clean build.
build/dc/src/core/shell.o: CPPFLAGS += -Os
