#ifndef CPU_H
#define CPU_H

#include <stdio.h>
#include "regs.h"
#include "memory.h"

class MOS6502 
{
    public:
    bool verbose = false;
    regs cpu_regs;
    memory cpu_mem;

    void reset()
    {
        cpu_regs.reg_a = 0x00;
        cpu_regs.reg_x = 0x00;
        cpu_regs.reg_y = 0x00;
        cpu_regs.reg_p = 0x24;
        cpu_regs.reg_s = 0xFD;
        cpu_regs.pc = 0x8000;
    }

    uint8_t fetch_byte()
    {
        uint8_t data = cpu_mem.read(cpu_regs.pc);
        cpu_regs.pc++;
        return data;
    }

    uint16_t addr_relative()
    {
        uint8_t byte_letto = fetch_byte();
        int8_t offset_con_segno = static_cast<int8_t>(byte_letto);
        int16_t offset_16bit = static_cast<int16_t>(offset_con_segno);
        return cpu_regs.pc + offset_16bit;
    }

    uint16_t addr_immediate()
    {
        uint16_t addr = cpu_regs.pc;
        cpu_regs.pc++;
        return addr;
    }

    uint16_t addr_absolute()
    {
        uint8_t low = fetch_byte();
        uint16_t high = fetch_byte();
        return (high << 8) | low;
    }

    bool load_rom(const char* file_path, uint16_t target_address)
    {
        FILE* file = fopen(file_path, "rb");
        if (!file) {
            printf("ERRORE: Impossibile aprire il file ROM: %s\n", file_path);
            return false;
        }

        fseek(file, 0, SEEK_END);
        long size = ftell(file);
        fseek(file, 0, SEEK_SET);

        if (target_address + size > 0x10000) {
            printf("ERRORE: La ROM (%ld byte) eccede i limiti della memoria dall'indirizzo 0x%04X!\n", size, target_address);
            fclose(file);
            return false;
        }

        for (long i = 0; i < size; ++i) {
            uint8_t byte_letto;
            if (fread(&byte_letto, 1, 1, file) == 1) {
                cpu_mem.write(target_address + i, byte_letto);
            }
        }

        fclose(file);
        printf("ROM Caricata: %ld byte scritti a partire da 0x%04X\n", size, target_address);

        cpu_regs.pc = target_address;
        return true;
    }

    // Reg state dumper
    void dump_state()
    {
        uint8_t p = cpu_regs.reg_p;
        printf("\n------------------- STATUS DUMP -------------------\n");
        printf(" PC: 0x%04X  |  A: 0x%02X  |  X: 0x%02X  |  Y: 0x%02X  |  S: 0x%02X\n", 
               cpu_regs.pc, cpu_regs.reg_a, cpu_regs.reg_x, cpu_regs.reg_y, cpu_regs.reg_s);
        printf(" Flags [NV-BDIZC]: %c%c%c%c%c%c%c%c (0x%02X)\n",
               (p & 0x80) ? 'N' : 'n',
               (p & 0x40) ? 'V' : 'v',
               (p & 0x20) ? 'U' : 'u',
               (p & 0x10) ? 'B' : 'b',
               (p & 0x08) ? 'D' : 'd',
               (p & 0x04) ? 'I' : 'i',
               (p & 0x02) ? 'Z' : 'z',
               (p & 0x01) ? 'C' : 'c', p);
        printf("---------------------------------------------------\n");
    }

    // Real Time Disassembler
    void disassemble(uint8_t opcode)
    {
        uint16_t current_pc = cpu_regs.pc - 1;
        printf("[0x%04X] Opcode: 0x%02X -> ", current_pc, opcode);

        switch(opcode)
        {
            case 0xEA: printf("NOP\n"); break;
            case 0xA9: printf("LDA #$ %02X (Immediate)\n", cpu_mem.read(cpu_regs.pc)); break;
            case 0xAD: printf("LDA $ %02X%02X (Absolute)\n", cpu_mem.read(cpu_regs.pc+1), cpu_mem.read(cpu_regs.pc)); break;
            case 0x8D: printf("STA $ %02X%02X (Absolute)\n", cpu_mem.read(cpu_regs.pc+1), cpu_mem.read(cpu_regs.pc)); break;
            case 0xA2: printf("LDX #$ %02X (Immediate)\n", cpu_mem.read(cpu_regs.pc)); break;
            case 0xAA: printf("TAX\n"); break;
            case 0x8A: printf("TXA\n"); break;
            case 0xA8: printf("TAY\n"); break;
            case 0x98: printf("TYA\n"); break;
            case 0xBA: printf("TSX\n"); break;
            case 0x9A: printf("TXS\n"); break;
            case 0xF0: printf("BEQ (Relative offset: %d)\n", static_cast<int8_t>(cpu_mem.read(cpu_regs.pc))); break;
            case 0xD0: printf("BNE (Relative offset: %d)\n", static_cast<int8_t>(cpu_mem.read(cpu_regs.pc))); break;
            case 0x30: printf("BMI (Relative offset: %d)\n", static_cast<int8_t>(cpu_mem.read(cpu_regs.pc))); break;
            case 0x10: printf("BPL (Relative offset: %d)\n", static_cast<int8_t>(cpu_mem.read(cpu_regs.pc))); break;
            case 0x90: printf("BCC (Relative offset: %d)\n", static_cast<int8_t>(cpu_mem.read(cpu_regs.pc))); break;
            case 0xC9: printf("CMP #$ %02X\n", cpu_mem.read(cpu_regs.pc)); break;
            case 0xE0: printf("CPX #$ %02X\n", cpu_mem.read(cpu_regs.pc)); break;
            case 0xC0: printf("CPY #$ %02X\n", cpu_mem.read(cpu_regs.pc)); break;
            case 0xCA: printf("DEX\n"); break;
            case 0x4C: printf("JMP $ %02X%02X\n", cpu_mem.read(cpu_regs.pc+1), cpu_mem.read(cpu_regs.pc)); break;
            case 0x20: printf("JSR $ %02X%02X\n", cpu_mem.read(cpu_regs.pc+1), cpu_mem.read(cpu_regs.pc)); break;
            case 0x60: printf("RTS\n"); break;
            case 0x48: printf("PHA\n"); break;
            case 0x68: printf("PLA\n"); break;
            case 0x08: printf("PHP\n"); break;
            case 0x28: printf("PLP\n"); break;
            case 0x69: printf("ADC #$ %02X\n", cpu_mem.read(cpu_regs.pc)); break;
            case 0xE9: printf("SBC #$ %02X\n", cpu_mem.read(cpu_regs.pc)); break;
            case 0x29: printf("AND #$ %02X\n", cpu_mem.read(cpu_regs.pc)); break;
            case 0x09: printf("ORA #$ %02X\n", cpu_mem.read(cpu_regs.pc)); break;
            case 0x49: printf("EOR #$ %02X\n", cpu_mem.read(cpu_regs.pc)); break;
            case 0x2C: printf("BIT $ %02X%02X\n", cpu_mem.read(cpu_regs.pc+1), cpu_mem.read(cpu_regs.pc)); break;
            case 0x0A: printf("ASL A\n"); break;
            case 0x4A: printf("LSR A\n"); break;
            case 0x2A: printf("ROL A\n"); break;
            case 0x6A: printf("ROR A\n"); break;
            default:   printf("UNKNOWN OPCODE\n"); break;
        }
    }

    void step()
        {
            uint8_t opcode = cpu_mem.read(cpu_regs.pc);

            if (verbose) {
                cpu_regs.pc++;
                disassemble(opcode);
                cpu_regs.pc--;
            }

            opcode = fetch_byte();

            switch(opcode)
            {
            case 0xEA: // NOP
                break;

            // OPERATION ON REG_A

            case 0xA9: // LDA immediate
            {
                uint16_t addr = addr_immediate();
                execute_lda(addr);
                break;
            }

            case 0xAD: // LDA absolute
            {
                uint16_t addr = addr_absolute();
                execute_lda(addr);
                break;
            }

            case 0x8D: // STA absloute
            {
                uint16_t addr = addr_absolute();
                execute_sta(addr);
                break;
            }

            case 0xA2: // LDX immediate
            {
                uint16_t addr = addr_immediate();
                execute_ldx(addr);
                break;
            }

            // TRANSFERS FROM REGS

            case 0xAA: // TAX A > X
            {
                transfer_reg(cpu_regs.reg_a, cpu_regs.reg_x);
                break;
            }

            case 0x8A: // TXA X > A
            {
                transfer_reg(cpu_regs.reg_x, cpu_regs.reg_a);
                break;
            }

            case 0xA8: // TAY A > Y
            {
                transfer_reg(cpu_regs.reg_a, cpu_regs.reg_y);
                break;
            }

            case 0x98: // TYA Y > A
            {
                transfer_reg(cpu_regs.reg_y, cpu_regs.reg_a);
                break;
            }

            case 0xBA: // TSX S > X
            {
                transfer_reg(cpu_regs.reg_s, cpu_regs.reg_x);
                break;
            }

            case 0x9A: // TXS X > S
            {
                cpu_regs.reg_s = cpu_regs.reg_x;
                break;
            }

            // BRANCHES

            case 0xF0: // BEQ
            {
                execute_branch(cpu_regs.get_f(regs::Z) == true);
                break;
            }

            case 0xD0: // BNE
            {
                execute_branch(cpu_regs.get_f(regs::Z) == false);
                break;
            }

            case 0x30: // BMI
            {
                execute_branch(cpu_regs.get_f(regs::N) == true);
                break;
            }

            case 0x10: // BPL
            {
                execute_branch(cpu_regs.get_f(regs::N) == false);
                break;
            }

            case 0x90: // BCC
            {
                execute_branch(cpu_regs.get_f(regs::C) == false);
                break;
            }

            // COMPARATIONS

            case 0xC9: // CMP (compare A)
            {
                uint16_t addr = addr_immediate();
                execute_compare(cpu_regs.reg_a, addr);
                break;
            }

            case 0xE0: // CPX (compare X)
            {
                uint16_t addr = addr_immediate();
                execute_compare(cpu_regs.reg_x, addr);
                break;
            }

            case 0xC0: // CPY (compare Y)
            {
                uint16_t addr = addr_immediate();
                execute_compare(cpu_regs.reg_y, addr);
                break;
            }

            // DECREMENTS

            case 0xCA: // DEX
            {
                cpu_regs.reg_x--;
                cpu_regs.set_f(regs::Z, cpu_regs.reg_x == 0);
                cpu_regs.set_f(regs::N, (cpu_regs.reg_x & 0x80) != 0);
                break;
            }

            // JUMPS

            case 0x4C: // JMP absolute
            {
                cpu_regs.pc = addr_absolute();
                break;
            }

            case 0x20:
            {
                execute_jsr();
                break;
            }

            case 0x60:
            {
                execute_rts();
                break;
            }

            // MANUAL JMPS
            case 0x48: // PHA
            {
                execute_pha();
                break;
            }

            case 0x68: // PLA
            {
                execute_pla();
                break;
            }

            case 0x08: // PHP
            {
                execute_php();
                break;
            }

            case 0x28: // PLP
            {
                execute_plp();
                break;
            }

            // MATHEMATICS AND LOGICS
            case 0x69: // ADC
            {
                uint16_t addr = addr_immediate();
                execute_adc(addr);
                break;
            }

            case 0xE9: // SBC
            {
                uint16_t addr = addr_immediate();
                execute_sbc(addr);
                break;
            }

            case 0x29: // AND Immediate
            {
                uint16_t addr = addr_immediate();
                execute_and(addr);
                break;
            }

            case 0x09: // ORA Immediate
            {
                uint16_t addr = addr_immediate();
                execute_ora(addr);
                break;
            }

            case 0x49: // EOR Immediate
            {
                uint16_t addr = addr_immediate();
                execute_eor(addr);
                break;
            }

            case 0x2C: // BIT Absolute
            {
                uint16_t addr = addr_absolute();
                execute_bit(addr);
                break;
            }

            // SHIFTS
            case 0x0A: // ASL Accumulator
            {
                execute_asl_accumulator();
                break;
            }

            case 0x4A: // LSR Accumulator
            {
                execute_lsr_accumulator();
                break;
            }

            case 0x2A: // ROL Accumulator
            {
                execute_rol_accumulator();
                break;
            }

            case 0x6A: // ROR Accumulator
            {
                execute_ror_accumulator();
                break;
            }

            default:
                break;
        }
    }

    // Regs operations
    void execute_lda(uint16_t addr)
    {
        cpu_regs.reg_a = cpu_mem.read(addr);
        cpu_regs.set_f(regs::Z, cpu_regs.reg_a == 0);
        cpu_regs.set_f(regs::N, (cpu_regs.reg_a & 0x80) != 0);
    }

    void execute_ldx(uint16_t addr)
    {
        cpu_regs.reg_x = cpu_mem.read(addr);
        cpu_regs.set_f(regs::Z, cpu_regs.reg_x == 0);
        cpu_regs.set_f(regs::N, (cpu_regs.reg_x & 0x80) != 0);
    }

    void execute_ldy(uint16_t addr)
    {
        cpu_regs.reg_y = cpu_mem.read(addr);
        cpu_regs.set_f(regs::Z, cpu_regs.reg_y == 0);
        cpu_regs.set_f(regs::N, (cpu_regs.reg_y & 0x80) != 0);
    }

    void execute_sta(uint16_t addr)
    {
        cpu_mem.write(addr, cpu_regs.reg_a);
    }

    void transfer_reg(uint8_t source, uint8_t& destination)
    {
        destination = source;
        cpu_regs.set_f(regs::Z, destination == 0);
        cpu_regs.set_f(regs::N, (destination & 0x80) != 0);
    }

    // Conditions
    void execute_branch(bool condition)
    {
        uint16_t target_addr = addr_relative();
        if (condition)
        {
            cpu_regs.pc = target_addr;
        }
    }

    void execute_compare(uint8_t reg_value, uint16_t addr)
    {
        uint8_t mem_value = cpu_mem.read(addr);
        int result = static_cast<int>(reg_value) - static_cast<int>(mem_value);
        cpu_regs.set_f(regs::C, reg_value >= mem_value);
        cpu_regs.set_f(regs::Z, reg_value == mem_value);
        cpu_regs.set_f(regs::N, (static_cast<uint8_t>(result) & 0x80 ) != 0);
    }

    // Stack operations
    void push_byte(uint8_t value)
    {
        cpu_mem.write(0x0100 + cpu_regs.reg_s, value);
        cpu_regs.reg_s--;
    }

    uint8_t pop_byte()
    {
        cpu_regs.reg_s++;
        return cpu_mem.read(0x0100 + cpu_regs.reg_s);
    }

    void push_word(uint16_t value)
    {
        push_byte((value >> 8) & 0xFF);
        push_byte(value & 0xFF);
    }

    uint16_t pop_word()
    {
        uint8_t low = pop_byte();
        uint8_t high = pop_byte();
        return (high << 8) | low;
    }

    void execute_jsr()
    {
        uint16_t target_addr = addr_absolute();
        push_word(cpu_regs.pc - 1);
        cpu_regs.pc = target_addr;
    }

    void execute_rts()
    {
        uint16_t return_addr = pop_word();
        cpu_regs.pc = return_addr + 1;
    }

    void execute_pha()
    {
        push_byte(cpu_regs.reg_a);
    }

    void execute_pla()
    {
        cpu_regs.reg_a = pop_byte();
        cpu_regs.set_f(regs::Z, cpu_regs.reg_a == 0);
        cpu_regs.set_f(regs::N, (cpu_regs.reg_a & 0x80) != 0);
    }

    void execute_php()
    {
        push_byte(cpu_regs.reg_p | regs::B | regs::U);
    }

    void execute_plp()
    {
        cpu_regs.reg_p = pop_byte();
    }

    // Math operation
    void execute_adc(uint16_t addr)
    {
        uint8_t mem_value = cpu_mem.read(addr);
        uint8_t carry_in = cpu_regs.get_f(regs::C) ? 1 : 0;
        uint16_t sum = cpu_regs.reg_a + mem_value + carry_in;
        
        cpu_regs.set_f(regs::C, sum > 0xFF);
        uint8_t result = static_cast<uint8_t>(sum & 0xFF);
        bool overflow = (~(cpu_regs.reg_a ^ mem_value) & (cpu_regs.reg_a ^ result)) & 0x80;
        cpu_regs.set_f(regs::V, overflow);
        
        cpu_regs.reg_a = result;
        cpu_regs.set_f(regs::Z, cpu_regs.reg_a == 0);
        cpu_regs.set_f(regs::N, (cpu_regs.reg_a & 0x80) != 0);
    }

    void execute_sbc(uint16_t addr)
    {
        uint8_t mem_value = cpu_mem.read(addr);
        uint8_t inverted_mem = ~mem_value;
        uint8_t carry_in = cpu_regs.get_f(regs::C) ? 1 : 0;
        uint16_t sum = cpu_regs.reg_a + inverted_mem + carry_in;
        
        cpu_regs.set_f(regs::C, sum > 0xFF);
        uint8_t result = static_cast<uint8_t>(sum & 0xFF);
        bool overflow = (~(cpu_regs.reg_a ^ inverted_mem) & (cpu_regs.reg_a ^ result)) & 0x80;
        cpu_regs.set_f(regs::V, overflow);
        
        cpu_regs.reg_a = result;
        cpu_regs.set_f(regs::Z, cpu_regs.reg_a == 0);
        cpu_regs.set_f(regs::N, (cpu_regs.reg_a & 0x80) != 0);
    }

    // Logic operations
    void execute_and(uint16_t addr)
    {
        uint8_t mem_value = cpu_mem.read(addr);
        cpu_regs.reg_a &= mem_value;
        cpu_regs.set_f(regs::Z, cpu_regs.reg_a == 0);
        cpu_regs.set_f(regs::N, (cpu_regs.reg_a & 0x80) != 0);
    }

    void execute_ora(uint16_t addr)
    {
        uint8_t mem_value = cpu_mem.read(addr);
        cpu_regs.reg_a |= mem_value;
        cpu_regs.set_f(regs::Z, cpu_regs.reg_a == 0);
        cpu_regs.set_f(regs::N, (cpu_regs.reg_a & 0x80) != 0);
    }

    void execute_eor(uint16_t addr)
    {
        uint8_t mem_value = cpu_mem.read(addr);
        cpu_regs.reg_a ^= mem_value;
        cpu_regs.set_f(regs::Z, cpu_regs.reg_a == 0);
        cpu_regs.set_f(regs::N, (cpu_regs.reg_a & 0x80) != 0);
    }

    void execute_bit(uint16_t addr)
    {
        uint8_t mem_value = cpu_mem.read(addr);
        uint8_t and_result = cpu_regs.reg_a & mem_value;
        cpu_regs.set_f(regs::Z, and_result == 0);
        cpu_regs.set_f(regs::N, (mem_value & 0x80) != 0);
        cpu_regs.set_f(regs::V, (mem_value & 0x40) != 0);
    }

    // Shifts
    void execute_asl_accumulator()
    {
        cpu_regs.set_f(regs::C, (cpu_regs.reg_a & 0x80) != 0);
        cpu_regs.reg_a <<= 1;
        cpu_regs.set_f(regs::Z, cpu_regs.reg_a == 0);
        cpu_regs.set_f(regs::N, (cpu_regs.reg_a & 0x80) != 0);
    }

    void execute_lsr_accumulator()
    {
        cpu_regs.set_f(regs::C, (cpu_regs.reg_a & 0x01) != 0);
        cpu_regs.reg_a >>= 1;
        cpu_regs.set_f(regs::Z, cpu_regs.reg_a == 0);
        cpu_regs.set_f(regs::N, (cpu_regs.reg_a & 0x80) != 0);
    }

    void execute_rol_accumulator()
    {
        uint8_t old_carry = cpu_regs.get_f(regs::C) ? 1 : 0;
        bool next_carry = (cpu_regs.reg_a & 0x80) != 0;
        cpu_regs.reg_a = (cpu_regs.reg_a << 1) | old_carry;
        cpu_regs.set_f(regs::C, next_carry);
        cpu_regs.set_f(regs::Z, cpu_regs.reg_a == 0);
        cpu_regs.set_f(regs::N, (cpu_regs.reg_a & 0x80) != 0);
    }

    void execute_ror_accumulator()
    {
        uint8_t old_carry = cpu_regs.get_f(regs::C) ? 0x80 : 0x00;
        bool next_carry = (cpu_regs.reg_a & 0x01) != 0;
        cpu_regs.reg_a = (cpu_regs.reg_a >> 1) | old_carry;
        cpu_regs.set_f(regs::C, next_carry);
        cpu_regs.set_f(regs::Z, cpu_regs.reg_a == 0);
        cpu_regs.set_f(regs::N, (cpu_regs.reg_a & 0x80) != 0);
    }
};

#endif