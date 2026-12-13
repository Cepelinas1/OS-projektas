#pragma once

#include <cstdint>
#include <algorithm>
#include <random>

class RamManager {
private:
    bool usedBlocks[176] = {false};
    int blockNumbers[176];

public:
    RamManager() {
        for (int i = 0; i < 16; ++i){
            usedBlocks[i] = true;
        }
        for (int i = 0; i < 176; ++i){
            blockNumbers[i] = i;
        }

        std::random_device rd;
        std::mt19937 gen(rd());

        std::shuffle(blockNumbers + 16, blockNumbers + 176, gen);
    }

    bool assign(uint16_t* blocks, uint16_t count) {
        uint16_t assigned = 0;

        for (int i = 16; i < 176 && assigned < count; ++i) {
            if (!usedBlocks[blockNumbers[i]]) {
                usedBlocks[blockNumbers[i]] = true;
                blocks[assigned++] = blockNumbers[i];
            }
        }

        if (assigned == count){
            return true;
        }

        for (int i = 0; i < assigned; ++i) {
            usedBlocks[blocks[i]] = false;
        }

        return false;
    }

    void unassign(uint16_t* blocks, uint16_t count) {
        for (uint16_t i = 0; i < count; ++i) {
            if (blocks[i] >= 16 && blocks[i] < 176){
                usedBlocks[blocks[i]] = false;
            }
        }
    }
};