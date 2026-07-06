#include <stdio.h>
#include <string.h>
#include "cpu.h"

int main(int argc, char* argv[]) 
{
    if (argc < 2) {
        printf("Using: %s <rom_path> [-v]\n", argv[0]);
        printf("Options:\n");
        printf("  -v    verbose with dumping.\n");
        return -1;
    }

    const char* rom_path = nullptr;
    bool enable_verbose = false;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0) {
            enable_verbose = true;
        } else {
            rom_path = argv[i];
        }
    }

    if (!rom_path) {
        printf("ERRORE: Specificare un file ROM da caricare.\n");
        return -1;
    }

    MOS6502 cpu;
    cpu.reset();
    cpu.verbose = enable_verbose;

    printf("=== EMULATORE MOS 6502 CLI ===\n");
    
    if (!cpu.load_rom(rom_path, 0x8000)) {
        return -1;
    }

    printf("Esecuzione avviata. Premere CTRL+C per interrompere.\n");
    printf("---------------------------------------------------\n");

    uint16_t last_pc = 0;
    
    while (true) {
        if (cpu.cpu_regs.pc == last_pc) {
            break;
        }
        last_pc = cpu.cpu_regs.pc;

        cpu.step();

        if (cpu.verbose) {
            cpu.dump_state();
        }
    }

    printf("\n=== STOP ===\n");
    return 0;
}