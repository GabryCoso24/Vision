ENTRY(_start)
SECTIONS
{
    /* Inizia a 1MB di indirizzo fisico */
    . = 1M;
    
    /* Sezione multiboot per GRUB */
    .multiboot : {
        *(.multiboot)
    }
    
    /* Sezioni codice ed esecuzione */
    .text ALIGN(4K) : {
        *(.text*)
    }
    
    /* Sezioni dati di sola lettura */
    .rodata ALIGN(4K) : {
        *(.rodata*)
    }
    
    /* Sezioni dati inizializzati */
    .data ALIGN(4K) : {
        *(.data*)
    }
    
    /* Sezioni dati non inizializzati */
    .bss ALIGN(4K) : {
        *(COMMON)
        *(.bss*)
    }
}
