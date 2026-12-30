ENTRY(start)
SECTIONS{ . = 0x11000; .text : {*(.text*) *(.rodata*)} . = ALIGN(0x1000); .data : { iat = .; *(.iat) iat_end = .; LONG(0) *(.data*) data_end = .; } .bss : {*(.bss*) *(COMMON)} bss_end = .; /DISCARD/ : {*(.ARM.*) *(.comment) *(.note*)} }
