#ifndef REGS_H
#define REGS_H

#include <cstdint>

constexpr uint16_t STACK_MAX = 0x1FF;
constexpr uint16_t STACK_MIN = 0x100;

struct regs
{
    uint8_t reg_a = 0x00;
    uint8_t reg_x = 0x00;
    uint8_t reg_y = 0x00;
    uint8_t reg_p = 0xF3;
    uint8_t reg_s = 0xFD;
    uint16_t pc = 0x0000;

    enum Flags: uint8_t 
    {
        // cpu flags
        C = (1 << 0), // carry
        Z = (1 << 1), // zero
        I = (1 << 2), // interrupt disable
        D = (1 << 3), // decimal mode
        B = (1 << 4), // break 
        U = (1 << 5), // unused
        V = (1 << 6), // overflow
        N = (1 << 7), // negative
    };

    void set_f(Flags flag, bool condition)
    {
        if (condition) reg_p |= flag;
        else reg_p &= ~flag;
    }

    bool get_f(Flags flag) 
    const {
        return (reg_p & flag) != 0;
    }
};

#endif