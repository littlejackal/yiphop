# yiphop builds with GNU make, which reads GNUmakefile instead of this
# file. Only other makes (IRIX make, smake) read this, to say so.

all check test generate clean macos-arm64 macos-x86_64 irix-n32:
	@echo "yiphop builds with GNU make: run gmake (docs/BUILDING.md)"; exit 1
