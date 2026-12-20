#pragma once

#include "RM.hpp"
#include <cstdint>
#include <vector>
#include <iomanip>

using namespace std;

class VirtualMachine {
    private:
    CPU &cpu;
    RAM &ram;
    HardDrive& hardDrive;
    ChannelDevice& channelDevice;

    uint16_t PLR;
    uint32_t IC;

    public:
    bool openFiles[16] = {};
    uint32_t filePositions[16] = {};

    bool halted = false;

    VirtualMachine(CPU &cpu, RAM &ram, uint16_t blocks[17], 
                    HardDrive& hardDrive, ChannelDevice& channelDevice)
                    : cpu(cpu), ram(ram), PLR(blocks[0] * 64),
                    hardDrive(hardDrive), channelDevice(channelDevice){
    }

    uint32_t* interruptHandler(uint8_t SI, uint32_t R1, uint32_t R2, uint16_t address){
        uint32_t *data = new uint32_t[8]{};
        data[0] = 0;
        data[1] = 0;
        data[2] = 0;
        data[3] = 0;
        data[4] = 0;
        data[5] = 0;
        data[6] = 0;
        data[7] = PLR;

        if(SI == CPU::GD){
            uint32_t id = R1;
            uint32_t length = R2;

            if(id >= 16 || !openFiles[id]){
                cout << "File is not open" << endl;
                R1 = UINT32_MAX;
            }
            else{
                data[1] = address;
                data[2] = filePositions[id];
                data[3] = length;
                data[4] = id;
                data[5] = ChannelDevice::DRIVE;
                data[6] = ChannelDevice::USERMEM;
                filePositions[id] += length;
            }
        }
        else if(SI == CPU::PD){
            uint32_t id = R1;
            uint32_t length = R2;

            if(id >= 16 || !openFiles[id]){
                cout << "File is not open" << endl;
                R1 = UINT32_MAX;
            }
            else{
                data[0] = address;
                data[2] = filePositions[id];
                data[3] = length;
                data[4] = id;
                data[5] = ChannelDevice::USERMEM;
                data[6] = ChannelDevice::DRIVE;
                filePositions[id] += length;
            }
        }
        else if(SI == CPU::IN){
            data[1] = address;
            data[3] = R1;
            data[5] = ChannelDevice::INPUT;
            data[6] = ChannelDevice::USERMEM;
        }
        else if(SI == CPU::OU){
            data[0] = address;
            data[3] = R1;
            data[5] = ChannelDevice::USERMEM;
            data[6] = ChannelDevice::OUTPUT;
        }
        else if(SI == CPU::OPEN_FILE){
            data[0] = ram.getWord(cpu.getPagingAddress(address)); cout << "\nFILENAME: " << data[0];
            data[1] = ram.getWord(cpu.getPagingAddress(address + 4)); cout << " " << data[1] << "\n";
            data[6] = ChannelDevice::DRIVE;
        }
        else if(SI == CPU::CLOSE_FILE){
            uint32_t id = R1;

            if(id < 16 && openFiles[id]){
                openFiles[id] = false;
                filePositions[id] = 0;
            }
            else{
                cout << "File is not open." << endl;
            }

            return NULL;
        }
        else if(SI == CPU::DELETE_FILE){
            uint32_t id = R1;

            if(id < 16){
                data[0] = id;
                data[6] = 0;
                openFiles[id] = false;
                filePositions[id] = 0;
            }
            else{
                cout << "Could not delete file." << endl;
            }
            return NULL;
        }
        else if(SI == CPU::CHANGE_FILE_POINTER){
            uint32_t id = R1;

            if(id < 16 && openFiles[id]){
                filePositions[id] = R2;
            }
            else{
                cout << "File is not open." << endl;
            }

            return NULL;
        }

        return data;
    }

    void run(){
        cpu.PLR = PLR;
        cpu.IC = IC;

        cpu.run();

        IC = cpu.IC;
    }

    void stop(){
        halted = true;
    }

    uint16_t getPLR() const {
        return PLR;
    }

    uint32_t getIC() const {
        return IC;
    }

    void setIC(uint32_t IC) {
        this->IC = IC;
        cpu.IC = IC;
    }
};