
#include "OS.hpp"
#include <iostream>
#include <memory>
#include <thread>
#include <chrono>

using namespace std;

void interruptHandler(uint8_t PI, uint8_t SI, uint16_t address) {
    // The VM wrapper handles VM interrupts.
    // This callback is retained for the CPU constructor.
}

RAM ram;
Keyboard keyboard;
Screen screen;
HardDrive hardDrive;
ChannelDevice channelDevice(ram, hardDrive, keyboard, screen);
CPU cpu(ram, channelDevice, interruptHandler);
RamManager ramManager;

int main() {
    cpu.MODE = CPU::SUPERVISOR;

    Kernel kernel(&cpu);

    // Create the OS.
    StartStop *startStop = new StartStop(
        &kernel, 0, "StartStop", 100, nullptr,
        channelDevice, cpu, ramManager, ram, hardDrive
    );

    kernel.addProcess(startStop);

    // Start the scheduler.
    kernel.schedule();

    cout << "MOS started." << endl;
    cout << "Enter a program name when requested." << endl;

    while (kernel.processes->count > 0) {

        Process *process = kernel.currentProcess;

        if (process == nullptr) {
            kernel.schedule();

            if (kernel.currentProcess == nullptr) {
                cout << "No runnable processes. OS is blocked." << endl;
                break;
            }

            continue;
        }

        if (process->state == RUN) {
            process->executeStep();
        }

        // Small delay so the output is readable while debugging.
        this_thread::sleep_for(chrono::milliseconds(1));
    }

    cout << "MOS stopped." << endl;

    return 0;
}
