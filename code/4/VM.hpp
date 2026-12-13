#pragma once

#include "RM.hpp"
#include <cstdint>
#include <vector>

using namespace std;

class VirtualMachine {
    private:
    CPU &cpu;
    RAM &ram;
    HardDrive& hardDrive;
    ChannelDevice& channelDevice;
    bool openFiles[16] = {};
    uint32_t filePositions[16] = {};

    uint16_t PLR;
    uint32_t IC;

    public:
    bool halted = false;

    VirtualMachine(CPU &cpu, RAM &ram, uint16_t blocks[17], 
                    HardDrive& hardDrive, ChannelDevice& channelDevice)
                    : cpu(cpu), ram(ram), PLR(blocks[0] * 64),
                    hardDrive(hardDrive), channelDevice(channelDevice){
        // Setting paging table with assigned blocks
        for(int i = 0; i < 16; ++i){
            ram.setWord(PLR + i * 4, blocks[i + 1]);
        }
    }

    void testInterrupts(){
        if((cpu.PI + cpu.SI) > 0 || cpu.TI == 0){
            cpu.MODE = CPU::SUPERVISOR;
            uint16_t address = 0;
            if(cpu.SI == CPU::GD || cpu.SI == CPU::PD || cpu.SI == CPU::IN || cpu.SI == CPU::OU || cpu.SI == CPU::OPEN_FILE){
            uint16_t instructionAddress = cpu.getPagingAddress(cpu.IC - 4);

            address = (ram.getByte(instructionAddress + 2) >= 'A' ?
                       ram.getByte(instructionAddress + 2) - 'A' + 10 :
                       ram.getByte(instructionAddress + 2) - '0') * 16;

            address += (ram.getByte(instructionAddress + 3) >= 'A' ?
                        ram.getByte(instructionAddress + 3) - 'A' + 10 :
                        ram.getByte(instructionAddress + 3) - '0');
            address *= 4;
            }
            interruptHandler(cpu.PI, cpu.SI, address);
        }
    }

    void interruptHandler(uint8_t PI, uint8_t SI, uint16_t address){
        uint16_t savedIC = cpu.IC;
        uint8_t savedMode = cpu.MODE;

        cout<< "GOT INTERRUPT :^O --> " << static_cast<int>(PI) << " " << static_cast<int>(SI) << "\n";

        uint32_t savedR1 = cpu.R1;

        cpu.R1 = 10;
        uint8_t resetInstruction[4] = {'R', 'S', 'T', 'I'};
        cpu.executeInstruction(resetInstruction);

        cpu.R1 = savedR1;

        if(PI != 0){
            cout << "\nPI: ";
            switch(PI){
                case CPU::BAD_ADDRESS:
                    cout << "Invalid memory address";
                    halted = true;
                    break;
                case CPU::BAD_INSTRUCTION:
                    cout << "Invalid instruction";
                    halted = true;
                    break;
                case CPU::BAD_ASSIGNMENT:
                    cout << "Invalid assignment";
                    halted = true;
                    break;
                case CPU::DIVISION_BY_0:
                    cout << "Division by zero";
                    halted = true;
                    break;
            }
            cout << endl;
        }
        else if(SI == CPU::GD){ // GDxy
            uint32_t id = cpu.R1;
            uint32_t length = cpu.R2;

            if(id >= 16 || !openFiles[id]){
                cout << "File is not open" << endl;
                cpu.R1 = UINT32_MAX;
            }
            else{
                channelDevice.ST = ChannelDevice::DRIVE;
                channelDevice.DT = ChannelDevice::USERMEM;
                channelDevice.ID = id;
                channelDevice.OF = filePositions[id];
                channelDevice.DB = address;
                channelDevice.SN = length;

                uint8_t instruction[4] = {'X', 'C', 'H', 'G'};
                cpu.executeInstruction(instruction);

                filePositions[id] += length;
            }
        }
        else if(SI == CPU::PD){ // PDxy
            uint32_t id = cpu.R1;
            uint32_t length = cpu.R2; cout << hex << static_cast<long>(id) << " " << static_cast<long>(length) << "\n";

            if(id >= 16 || !openFiles[id]){
                cout << "File is not open" << endl;
                cpu.R1 = UINT32_MAX;
            }
            else{
                channelDevice.ST = ChannelDevice::USERMEM;
                channelDevice.DT = ChannelDevice::DRIVE;
                channelDevice.ID = id;
                channelDevice.OF = filePositions[id];
                channelDevice.SB = address;
                channelDevice.SN = length;

                uint8_t instruction[4] = {'X', 'C', 'H', 'G'};
                cpu.executeInstruction(instruction);

                filePositions[id] += length;
            }
        }
        else if(SI == CPU::HALT){
            this->halted = true;
        }
        else if(SI == CPU::IN){ // INxy

            cout << "WRITE INPUT (" << static_cast<long>(cpu.R1) << " symbols): ";

            channelDevice.ST = ChannelDevice::INPUT;
            channelDevice.DT = ChannelDevice::USERMEM;
            channelDevice.DB = address;
            channelDevice.SN = cpu.R1;

            uint8_t instruction[4] = {'X', 'C', 'H', 'G'};
            cpu.executeInstruction(instruction);
        }
        else if(SI == CPU::OU){ // OUxy

            cout << "OUTPUT: ";

            channelDevice.ST = ChannelDevice::USERMEM;
            channelDevice.DT = ChannelDevice::OUTPUT;
            channelDevice.SB = address;
            channelDevice.SN = cpu.R1;

            uint8_t instruction[4] = {'X', 'C', 'H', 'G'};
            cpu.executeInstruction(instruction);

            cout << endl;
        }
        else if(SI == CPU::OPEN_FILE){ // Open file
            uint32_t name1 = ram.getWord(cpu.getPagingAddress(address));
            uint32_t name2 = ram.getWord(cpu.getPagingAddress(address + 4));

            channelDevice.ST = 0;
            channelDevice.DT = ChannelDevice::DRIVE;
            channelDevice.SB = name1;
            channelDevice.DB = name2;

            uint8_t instruction[4] = {'X', 'C', 'H', 'G'};
            cpu.executeInstruction(instruction);

            uint32_t id = channelDevice.ID;

            if(id == UINT32_MAX || id >= 16){
                cout << "File not found." << endl;
                cpu.R1 = UINT32_MAX;
            }
            else{
                openFiles[id] = true;
                filePositions[id] = 0;
                cpu.R1 = id;
            }
        }
        else if(SI == CPU::CLOSE_FILE){ // Close file
            uint32_t id = cpu.R1;

            if(id < 16 && openFiles[id]){
                openFiles[id] = false;
                filePositions[id] = 0;
            }
            else{
                cout << "File is not open." << endl;
            }
        }
        else if(SI == CPU::DELETE_FILE){ // Delete file
            uint32_t id = cpu.R1;

            if(id < 16){
                channelDevice.ST = ChannelDevice::DRIVE;
                channelDevice.DT = 0;
                channelDevice.ID = id;

                uint8_t instruction[4] = {'X', 'C', 'H', 'G'};
                cpu.executeInstruction(instruction);

                openFiles[id] = false;
                filePositions[id] = 0;
            }
            else{
                cout << "Could not delete file." << endl;
            }
        }
        else if(SI == CPU::CHANGE_FILE_POINTER){ // Change file position
            uint32_t id = cpu.R1;

            if(id < 16 && openFiles[id]){
                filePositions[id] = cpu.R2;
            }
            else{
                cout << "File is not open." << endl;
            }
        }
        else if(cpu.TI == 0){
            cpu.TI = 10;
        }

        cpu.IC = savedIC;
        cpu.MODE = CPU::USER;
    }

    void run(){
        cpu.PLR = PLR;

        cpu.run();
        testInterrupts();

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