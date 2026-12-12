#include "RM.hpp"
#include "VM.hpp"
#include <iostream>
#include <vector>
#include <algorithm>
#include <random>
#include <iomanip>
#include <memory>
using namespace std;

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

void interruptHandler(uint8_t PI, uint8_t SI, uint16_t address);

RAM ram;
Keyboard keyboard;
Screen screen;
HardDrive hardDrive;
ChannelDevice channelDevice(ram, hardDrive, keyboard, screen);
CPU cpu(ram, channelDevice, interruptHandler);
RamManager ramManager;

bool halted = false;
int inputCount = 0;

VirtualMachine* activeVM = nullptr;

void interruptHandler(uint8_t PI, uint8_t SI, uint16_t address) {
    if(activeVM != nullptr){
        activeVM->interruptHandler(PI, SI, address);
    }
}

std::unique_ptr<VirtualMachine> createVM(uint32_t name1, uint32_t name2){
    channelDevice.setCPU(cpu);

    // Assigning memory for VM
    uint16_t assignedBlocks[17];

    if(!ramManager.assign(assignedBlocks, 17)){
        cout << "RAN OUT OF MEMORY >:^O" << endl;
        return NULL;
    }

    // Set up VM and paging table
    auto vm = std::make_unique<VirtualMachine>(cpu, ram, assignedBlocks, hardDrive, channelDevice);

    cpu.PLR = vm->getPLR();

    // Open program file
    channelDevice.ST = 0;
    channelDevice.DT = ChannelDevice::DRIVE;
    channelDevice.SB = name1;
    channelDevice.DB = name2;

    uint8_t instruction[4] = {'X', 'C', 'H', 'G'};
    cpu.executeInstruction(instruction);

    uint32_t fileID = channelDevice.ID;
    uint32_t size = channelDevice.SN;

    if(fileID == UINT32_MAX){
        cout << "Program file not found." << endl;
        return NULL;
    }

    // Load program into supervisor memory
    if(size < 8 || size > 1024){
        cout << "Invalid program size." << endl;
        return NULL;
    }

    channelDevice.ST = ChannelDevice::DRIVE;
    channelDevice.DT = ChannelDevice::SUPERVISORMEM;
    channelDevice.ID = fileID;
    channelDevice.OF = 0;
    channelDevice.DB = 0;
    channelDevice.SN = size;

    cpu.executeInstruction(instruction);

    // First instruction
    uint32_t entryPoint = ram.getWord(0);

    // Transfer program from supervisor memory to user memory
    channelDevice.ST = ChannelDevice::SUPERVISORMEM;
    channelDevice.DT = ChannelDevice::USERMEM;
    channelDevice.SB = 4;
    channelDevice.DB = 0;
    channelDevice.SN = size - 4;

    cpu.executeInstruction(instruction);

    vm->setIC(entryPoint * 4);

    // cout << "\nPaging:\n";
    // for(int i = 0; i < 17; i++){
    //     cout << dec << "Virtual memory block " << i << " is User memory block " << assignedBlocks[i] << "\n";
    // }

    return vm;
}

int main(){
    start:

    cpu.MODE = CPU::SUPERVISOR;

    // uint32_t name11 = 0x494E4C4F; // INLO
    // uint32_t name12 = 0x4F504558; // OPEX

    // uint32_t name21 = 0x494E504F; // INPO
    // uint32_t name22 = 0x55544558; // UTEX

    // uint32_t name31 = 0x46544553; // FTES
    // uint32_t name32 = 0x54534558; // TSEX

    std::unique_ptr<VirtualMachine> tempVM;
    VirtualMachine* vm = NULL;
    while(tempVM == NULL){
        cout << "Type the name of a program: ";
        string input;
        cin >> input;

        char c;
        while((c = getchar()) != '\n' && c != EOF);

        uint32_t name1;
        uint32_t name2;

        for(char &c : input){
            c = toupper((unsigned char)c);
        }

        if(input.length() != 8){
            cout << "Invalid name length >:^(\n" << endl;
        }
        else{
            name1 = 0;
            name2 = 0;

            for(int i = 0; i < 4; i++) {
                name1 = (name1 << 8) | (unsigned char)input[i];
                name2 = (name2 << 8) | (unsigned char)input[i + 4];
            }
            tempVM = createVM(name1, name2);
        }
    }

    vm = tempVM.get();

    cout << "\nSTARTING PROGRAM :^)\n";
    cout << "'a' to advance, 'm' to print memory, 'r' to print all memory, 'c' to print channel device registers, 'd' to print hard drive information, 'f' to run in full \n";

    activeVM = vm;

    cpu.IC = vm->getIC();
    cpu.PLR = vm->getPLR();

    cpu.TI = 10;
    cpu.MODE = CPU::USER;

    char input;
    while(!vm->halted && input != 'f' && (input = getchar()) != EOF){
        char c;
        while((c = getchar()) != '\n' && c != EOF);
        if(input == 'a'){
            cout << "Current CPU register values:\n";
            cout << hex << " R1:" << static_cast<long>(cpu.R1) << " R2:" << static_cast<long>(cpu.R2) << " IC:" << static_cast<long>(cpu.IC) << " SF:" << static_cast<long>(cpu.SF) << " MODE:" 
                 << cpu.MODE << " PLR:" << static_cast<long>(cpu.PLR) << " PI:" << static_cast<long>(cpu.PI) << " SI:" << static_cast<long>(cpu.SI) 
                 << " TI:" << static_cast<long>(cpu.TI) << "\n";

            cout << " Executing instruction: ";
            uint32_t instructionWord = ram.getWord(cpu.getPagingAddress(cpu.IC));
            uint8_t instruction[4] = {(instructionWord >> 24) & 0xFF, (instructionWord >> 16) & 0xFF, (instructionWord >> 8) & 0xFF, instructionWord & 0xFF};
            for(int i = 0; i < 4; ++i){
                cout << static_cast<char>(instruction[i]);
            }
            cout<<"\n";
            
            vm->run();
        }
        else if(input == 'm'){
            cout << hex << setfill('0');
            for(uint32_t address = 0; address < 16 * 64; address += 4){
                if(address % 64 == 0){
                    cout << "\n" << setw(4) << address / 64 << ": ";
                }
                cout << setw(8) << ram.getWord(cpu.getPagingAddress(address)) << " ";
            }
            cout << dec << setfill(' ') << "\n";
        }
        else if(input == 'r'){
            cout << hex << setfill('0');
            for(uint32_t address = 0; address < 176 * 64; address += 4){
                if(address % 64 == 0){
                    cout << "\n" << setw(4) << address / 64 << ": ";
                }
                cout << setw(8) << ram.getWord(address) << " ";
            }
            cout << dec << setfill(' ') << "\n";
        }
        else if(input == 'c'){
            cout << "Current channel device register values:\n";
            cout << hex << " SB:" << static_cast<long>(channelDevice.SB) << " DB:" << static_cast<long>(channelDevice.DB) << " OF:" << static_cast<long>(channelDevice.OF) 
                 << " SN:" << static_cast<long>(channelDevice.SN) << " ID:" << static_cast<long>(channelDevice.ID) << " ST:" << static_cast<long>(channelDevice.ST) 
                 << " DT:" << static_cast<long>(channelDevice.DT) << "\n";
        }
        else if(input == 'd'){
            cout << "Current hard drive status:\n";
            cout << hex << " SIZE:" << static_cast<long>(hardDrive.diskSize) << " NEXT FREE ADDRESS:" << static_cast<long>(hardDrive.nextFreeAddress)
                 << " FILE COUNT:" << static_cast<long>(hardDrive.fileCount) << "\n";
            cout << "Files: \n";
            for(int i = 0; i < hardDrive.fileCount; ++i){
                cout << " NAME:" << static_cast<long>(hardDrive.files[i].name1) << static_cast<long>(hardDrive.files[i].name2) << " START:" << static_cast<long>(hardDrive.files[i].startAddress) << "\n";
            }
        }
    }
    if(input == 'f'){
        while(!vm->halted){
            vm->run();
        }
    }

    cout << "\nPROGRAM HALTED >:^(\n";
    // goto start;
}

