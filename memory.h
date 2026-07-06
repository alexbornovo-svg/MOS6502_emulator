#ifndef MEMORY_H
#define MEMORY_H

#include <cstdint>
#include <array>

struct memory
{
    std::array<uint8_t, 64 * 1024> ram{};

    uint8_t read(uint16_t address)
    const {
        return ram[address];
    }

    void write(uint16_t address, uint8_t data)
    {
        ram[address] = data;
    }
};

#endif