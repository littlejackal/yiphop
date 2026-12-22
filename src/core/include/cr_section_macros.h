// yiphop: the original MCUXpresso header placed variables and functions in
// linker sections of the MK66's memory map. On a workstation everything lives
// in ordinary memory, so these macros expand to nothing.

#ifndef CR_SECTION_MACROS_H_INCLUDED
#define CR_SECTION_MACROS_H_INCLUDED

#define __SECTION_EXT(type, bank, name)
#define __SECTION(type, bank)
#define __SECTION_SIMPLE(type)
#define __DATA_EXT(bank, name)
#define __DATA(bank)
#define __BSS_EXT(bank, name)
#define __BSS(bank)
#define __AFTER_VECTORS_EXT(name)
#define __AFTER_VECTORS
#define __RAM_FUNC_EXT(name)
#define __RAM_FUNC
#define __RAMFUNC_EXT(bank, name)
#define __RAMFUNC(bank)
#define __NOINIT_DEF
#define __NOINIT_EXT(bank, name)
#define __NOINIT(bank)
#define __RODATA_EXT(bank, name)
#define __RODATA(bank)
#define __TEXT_EXT(bank, name)
#define __TEXT(bank)

#endif
