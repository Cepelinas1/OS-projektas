
#include "OS.hpp"
#include <iostream>
#include <memory>
#include <thread>
#include <chrono>
#include <conio.h>
#include <iomanip>

using namespace std;

void interruptHandler(uint8_t PI, uint8_t SI, uint16_t address) {
    
}

RAM ram;
Keyboard keyboard;
Screen screen;
HardDrive hardDrive;
ChannelDevice channelDevice(ram, hardDrive, keyboard, screen);
CPU cpu(ram, channelDevice, interruptHandler);
RamManager ramManager;

int main() {
    channelDevice.setCPU(cpu);
    cpu.MODE = CPU::SUPERVISOR;

    Kernel kernel(&cpu);

    StartStop *startStop = new StartStop(&kernel, 0, "StartStop", 100, nullptr, channelDevice, cpu, ramManager, ram, hardDrive);

    kernel.addProcess(startStop);

    kernel.schedule();

    cout << "MOS started." << endl;
    cout << "Type 'l' to lauch program, 'c' to shutdown MOS, 'a' advances step, 'f' runs in full, 'm' prints memory, 'd' prints channel device status, 'h' prints hard drive status" << endl;

    bool fullRun = false;

    while (kernel.processes->count > 0) {
        if(!fullRun) {
            char input = _getch();
            while(input != 'a'){
                if(input == 'm'){
                    cout << hex << setfill('0');
                    for(uint32_t address = 0; address < 176 * 64; address += 4){
                        if(address % 64 == 0){
                            cout << "\n" << setw(4) << address / 64 << ": ";
                        }
                        cout << setw(8) << ram.getWord(address) << " ";
                    }
                    cout << dec << setfill(' ') << "\n";
                }
                else if(input == 'd'){
                    cout << "Current channel device register values:\n";
                    cout << hex << " SB:" << static_cast<long>(channelDevice.SB) << " DB:" << static_cast<long>(channelDevice.DB) << " OF:" << static_cast<long>(channelDevice.OF) 
                        << " SN:" << static_cast<long>(channelDevice.SN) << " ID:" << static_cast<long>(channelDevice.ID) << " ST:" << static_cast<long>(channelDevice.ST) 
                        << " DT:" << static_cast<long>(channelDevice.DT) << "\n";
                }
                else if(input == 'h'){
                    cout << "Current hard drive status:\n";
                    cout << hex << " SIZE:" << static_cast<long>(hardDrive.diskSize) << " NEXT FREE ADDRESS:" << static_cast<long>(hardDrive.nextFreeAddress)
                        << " FILE COUNT:" << static_cast<long>(hardDrive.fileCount) << "\n";
                    cout << "Files: \n";
                    for(int i = 0; i < hardDrive.fileCount; ++i){
                        cout << " NAME:" << static_cast<long>(hardDrive.files[i].name1) << static_cast<long>(hardDrive.files[i].name2) << " START:" << static_cast<long>(hardDrive.files[i].startAddress) << "\n";
                    }
                }
                else if  (input == 'c' || input == 'l'){
                    Resource *resource = kernel.resources->find("From user interface");

                    if (resource != NULL) {
                        ResElement *element = new ResElement;
                        element->data = new char(input);

                        resource->list->add(element);
                        kernel.allocateResource(resource);
                    }
                }
                else if (input == 'f'){
                    fullRun = true;
                    break;
                }

                input = _getch();
            }

            cout << "\n========== MOS STATUS ==========\n";
            cout << "Current process: ";
            if (kernel.currentProcess != NULL) {
                cout << kernel.currentProcess->userName
                    << " (ID: " << kernel.currentProcess->id
                    << ", Priority: " << kernel.currentProcess->priority
                    << ", Step: " << kernel.currentProcess->step << ")\n";
            }
            else {
                cout << "NONE\n";
            }
            auto printProcessList = [](const char *name, ProcessList *list) {
                cout << "\n" << name << " (" << list->count << "):\n";
                if (list->count == 0) {
                    cout << "  Empty\n";
                    return;
                }
                for (Process *p : list->processes) {
                    cout << "  " << left << setw(18) << p->userName
                        << " ID: " << setw(3) << p->id
                        << " Priority: " << setw(3) << p->priority
                        << " Step: " << p->step << "\n";
                }
            };
            printProcessList("RUNNING", kernel.runProc);
            printProcessList("READY", kernel.readyProc);
            printProcessList("BLOCKED", kernel.blockedProc);

            cout << "\n================================\n";
        }
        else{
            if (_kbhit()) {
                char input = _getch();
                
                if (input == 'f'){
                    fullRun = true;
                }
                else if (input == 'a'){
                    fullRun = false;
                    cout << "Type 'l' to lauch program, 'c' to shutdown MOS, 'a' advances step, 'f' runs in full, 'm' prints memory, 'd' prints channel device status, 'h' prints hard drive status" << endl;
                }
                else if  (input == 'c' || input == 'l'){
                    Resource *resource = kernel.resources->find("From user interface");

                    if (resource != NULL) {
                        ResElement *element = new ResElement;
                        element->data = new char(input);

                        resource->list->add(element);
                        kernel.allocateResource(resource);
                    }
                }
            }
        }

        if (kernel.currentProcess->userName != "VMProcess") {
            kernel.schedule();

            if (kernel.currentProcess == NULL) {
                cout << "NO RUNNABLE PROCESS >:^(" << endl;
                break;
            }
        }

        kernel.currentProcess->executeStep();
    }

    cout << "\nSHUTDOWN :^O" << endl;

    return 0;
}
