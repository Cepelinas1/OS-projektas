#pragma once

#include "Processes.hpp"
#include "VM.hpp"
#include "RamManager.hpp"
#include <iostream>
#include <string>
#include <cstdint>

class ReadFromInterface : public Process{
    private:
    uint32_t currentFileID = 0;
    uint32_t currentFileSize = 0;

    public:
    ReadFromInterface(Kernel *kernel, int id, string userName, int priority, Process *parent) 
                : Process(kernel, id, userName, priority, parent) {}

    ~ReadFromInterface(){

    }

    void executeStep(){
        switch(step){
            case 1:
                kernel->requestResource(this, "From user interface");
                ++step;
                break;
            case 2: {
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "From user interface") {
                        char *input = static_cast<char*>(element->data);

                        if(*input == 'c'){
                            step = 11;
                        }
                        else if(*input == 'l'){
                            ++step;
                        }
                        else{
                            step = 1;
                        }

                        delete input;
                        element->data = NULL;
                        ownedRes.erase(remove(ownedRes.begin(), ownedRes.end(), element), ownedRes.end());
                        break;
                    }
                }
                break;
            }
            case 3:
                kernel->requestResource(this, "Supervisor memory");
                ++step;
                break;
            case 4:
                kernel->requestResource(this, "Channel device");
                ++step;
                break;
            case 5: {
                uint32_t name1;
                uint32_t name2;

                while(1){
                    cout << "\nType the name of a program: ";
                    string input;
                    cin >> input;

                    char c;
                    while((c = getchar()) != '\n' && c != EOF);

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

                        break;
                    }
                }

                uint32_t *channelDeviceRegisters = new uint32_t[8] {name1, name2, 0, 0, 0, 0, ChannelDevice::DRIVE, 0};
                Resource *resource = kernel->createResource(this, "Task for ChannelDevice", 0);
                ResElement *element = new ResElement;
                element->data = channelDeviceRegisters;
                element->sender = this;
                resource->list->add(element);
                kernel->allocateResource(resource);

                ++step;
                break;
            }
            case 6:
                kernel->requestResource(this, "From ChannelDevice");
                ++step;
                break;
            case 7:
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "From ChannelDevice") {
                        Resource *resource = element->resource;

                        uint32_t *data = static_cast<uint32_t*>(element->data);
                        currentFileID = data[4];
                        currentFileSize = data[3];

                        delete[] data;
                        element->data = NULL;

                        kernel->transferResource(element->owner, this, element);
                        kernel->destroyResource(element->resource);
                        break;
                    }
                }

                if(currentFileID == UINT32_MAX){
                    uint32_t *error = new uint32_t(4);

                    Resource *errorResource = kernel->createResource(this, "Line in memory", 0);
                    ResElement *errorElement = new ResElement;
                    errorElement->data = error;
                    errorResource->list->add(errorElement);
                    kernel->allocateResource(errorResource);
                    
                    for (ResElement *element : ownedRes) {
                        if (element->resource->name == "Supervisor memory") {
                            kernel->releaseResource(element->resource, element);
                            break;
                        }
                    }

                    step = 1;
                    break;
                }

                kernel->requestResource(this, "Channel device");
                ++step;
                break;
            case 8: {
                uint32_t *channelDeviceRegisters = new uint32_t[8] {0, 0, 0, currentFileSize, currentFileID, ChannelDevice::DRIVE, ChannelDevice::SUPERVISORMEM, 0};
                Resource *resource = kernel->createResource(this, "Task for ChannelDevice", 0);
                ResElement *element = new ResElement;
                element->data = channelDeviceRegisters;
                element->sender = this;
                resource->list->add(element);
                kernel->allocateResource(resource);

                ++step;
                break;
            }
            case 9:
                kernel->requestResource(this, "From ChannelDevice");
                ++step;
                break;
            case 10: {
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "From ChannelDevice") {
                        Resource *resource = element->resource;
                        delete[] element->data;
                        element->data = NULL;
                        kernel->transferResource(element->owner, this, element);
                        kernel->destroyResource(resource);
                        break;
                    }
                }

                uint32_t *data = new uint32_t[2] {currentFileSize, currentFileID};

                Resource *resource = kernel->createResource(this, "Task in supervisor memory", 0);
                ResElement *element = new ResElement;
                element->data = data;
                resource->list->add(element);
                kernel->allocateResource(resource);

                for (Process *process : kernel->processes->processes) {
                    if (process->userName == "JCL") {
                        for (ResElement *element : ownedRes) {
                            if (element->resource->name == "Supervisor memory") {
                                kernel->transferResource(this, process, element);
                                break;
                            }
                        }
                        break;
                    }
                }

                step = 1;
                break;
            }
            case 11:
                kernel->createResource(this, "MOS end", 1);
                step = 1;
                break;
        }
    }
};

class JCL : public Process {
private:
    RAM &ram;

    uint32_t programSize = 0;
    uint32_t entryPoint = 0;

    vector<uint32_t> programBlocks;

public:
    JCL(Kernel *kernel, int id, string userName, int priority,
        Process *parent, RAM &ram)
        : Process(kernel, id, userName, priority, parent), ram(ram) {}

    void executeStep() {
        switch(step) {
            case 1:
                kernel->requestResource(this, "Task in supervisor memory");
                ++step;
                break;

            case 2: {
                programBlocks.clear();

                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Task in supervisor memory") {
                        uint32_t *data = static_cast<uint32_t*>(element->data);
                        programSize = data[0];

                        delete[] data;
                        element->data = NULL;
                        kernel->transferResource(element->owner, this, element);
                        kernel->destroyResource(element->resource);
                        break;
                    }
                }

                ++step;
                break;
            }

            case 3:
                entryPoint = ram.getWord(0);

                if (programSize < 8 || programSize > 1024 ||
                    entryPoint * 4 >= programSize - 4) {
                    step = 5;
                }
                else {
                    step = 7;
                }
                break;

            case 5: {
                uint32_t *data = new uint32_t(1);

                Resource *resource = kernel->createResource(this, "Line in memory", 0);
                ResElement *element = new ResElement;
                element->data = data;
                resource->list->add(element);
                kernel->allocateResource(resource);

                step = 6;
                break;
            }

            case 6:
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Task in supervisor memory") {
                        kernel->transferResource(element->owner, this, element);
                        kernel->destroyResource(element->resource);
                        break;
                    }
                }

                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Supervisor memory") {
                        kernel->releaseResource(element->resource, element);
                        break;
                    }
                }

                step = 1;
                break;

            case 7:
                if (programBlocks.size() * 256 + 4 >= programSize) {
                    step = 11;
                }
                else {
                    programBlocks.push_back(
                        static_cast<uint32_t>(programBlocks.size())
                    );
                    ++step;
                }
                break;

            case 8:
                step = 7;
                break;

            case 11:
                if (programBlocks.empty()) {
                    step = 13;
                }
                else {
                    step = 12;
                }
                break;

            case 12: {
                uint32_t *data = new uint32_t[3] {
                    programSize,
                    entryPoint,
                    static_cast<uint32_t>(programBlocks.size())
                };

                Resource *resource = kernel->createResource(this, "Task in drum", 0);
                ResElement *element = new ResElement;
                element->data = data;
                resource->list->add(element);
                kernel->allocateResource(resource);

                for (Process *process : kernel->processes->processes) {
                    if (process->userName == "MainProc") {
                        for (ResElement *element : ownedRes) {
                            if (element->resource->name == "Supervisor memory") {
                                kernel->transferResource(this, process, element);
                                break;
                            }
                        }
                        break;
                    }
                }

                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Task in supervisor memory") {
                        kernel->transferResource(element->owner, this, element);
                        kernel->destroyResource(element->resource);
                        break;
                    }
                }

                step = 1;
                break;
            }

            case 13:
                uint32_t *error = new uint32_t(2);

                Resource *errorResource = kernel->createResource(this, "Line in memory", 0);
                ResElement *errorElement = new ResElement;
                errorElement->data = error;
                errorResource->list->add(errorElement);
                kernel->allocateResource(errorResource);

                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Task in supervisor memory") {
                        kernel->transferResource(element->owner, this, element);
                        kernel->destroyResource(element->resource);
                        break;
                    }
                }

                for (Process *process : kernel->processes->processes) {
                    if (process->userName == "MainProc") {
                        for (ResElement *element : ownedRes) {
                            if (element->resource->name == "Supervisor memory") {
                                kernel->transferResource(this, process, element);
                                break;
                            }
                        }
                        break;
                    }
                }

                step = 1;
                break;
        }
    }
};

class VMProcess : public Process{
    private:
    VirtualMachine *vm;
    CPU *cpu;

    public:
    VMProcess(Kernel *kernel, int id, string userName, int priority, Process *parent, VirtualMachine *vm) 
                : Process(kernel, id, userName, priority, parent), vm(vm) {
        cpu = kernel->realMachine;
    }

    ~VMProcess(){

    }

    void executeStep(){
        switch(step){
            case 1:{
                cpu->TI = 10;
                ++step;
                break;
            }
            case 2:{
                cpu->MODE = CPU::USER;
                ++step;
                break;
            }
            case 3:{
                vm->run();
                if(cpu->PI + cpu->SI > 0 || cpu->TI == 0){
                    ++step;
                }
                break;
            }
            case 4:{
                step = 2;
                Resource *resource = kernel->createResource(this, "Interrupt", 0);
                ResElement *element = new ResElement;
                element->sender = this;
                resource->list->add(element);
                kernel->allocateResource(resource);
                break;
            }
        }
    }
};

class JobGovernor : public Process {
private:
    RamManager &ramManager;
    RAM &ram;
    CPU &cpu;
    HardDrive &hardDrive;
    ChannelDevice &channelDevice;

    uint32_t programSize = 0;
    uint32_t entryPoint = 0;

    uint16_t blocks[17] = {};
    VirtualMachine *vm = NULL;
    VMProcess *vmProcess = NULL;

    int interruptType = 0;
    int PI = 0;
    int SI = 0;

public:
    JobGovernor(Kernel *kernel, int id, string userName, int priority,
                Process *parent, RamManager &ramManager, RAM &ram,
                CPU &cpu, HardDrive &hardDrive, ChannelDevice &channelDevice)
        : Process(kernel, id, userName, priority, parent),
          ramManager(ramManager), ram(ram), cpu(cpu),
          hardDrive(hardDrive), channelDevice(channelDevice) {}

    ~JobGovernor() {}

    void executeStep() {
        switch(step) {
            case 1:
                kernel->requestResource(this, "Channel device");
                ++step;
                break;

            case 2: {
                if (!ramManager.assign(blocks, 17)) {
                    uint32_t *error = new uint32_t(3);

                    Resource *errorResource = kernel->createResource(this, "Line in memory", 0);
                    ResElement *errorElement = new ResElement;
                    errorElement->data = error;
                    errorResource->list->add(errorElement);
                    kernel->allocateResource(errorResource);
                    step = 8;
                    break;
                }

                for(int i = 0; i < 16; ++i){
                    ram.setWord(blocks[0] * 64 + i * 4, blocks[i + 1]);
                }

                cpu.PLR = blocks[0] * 64;

                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Task in drum") {
                        uint32_t *data = static_cast<uint32_t*>(element->data);

                        programSize = data[0];
                        entryPoint = data[1];

                        delete[] data;
                        element->data = NULL;
                        kernel->transferResource(element->owner, this, element);
                        kernel->destroyResource(element->resource);
                        break;
                    }
                }

                uint32_t *data = new uint32_t[8] {4, 0, 0, programSize - 4, 0, ChannelDevice::SUPERVISORMEM, ChannelDevice::USERMEM, blocks[0] * 64};

                Resource *resource = kernel->createResource(this, "Task for ChannelDevice", 0);
                ResElement *element = new ResElement;
                element->data = data;
                element->sender = this;
                resource->list->add(element);
                kernel->allocateResource(resource);

                ++step;
                break;
            }

            case 3:
                kernel->requestResource(this, "From ChannelDevice");
                ++step;
                break;

            case 4: {
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "From ChannelDevice") {
                        Resource *resource = element->resource;

                        uint32_t *data = static_cast<uint32_t*>(element->data);
                        delete[] data;
                        element->data = NULL;

                        kernel->transferResource(element->owner, this, element);
                        kernel->destroyResource(resource);
                        break;
                    }
                }
                
                ++step;
                break;
            }

            case 5: {
                vm = new VirtualMachine(cpu, ram, blocks, hardDrive, channelDevice);
                vm->setIC(entryPoint * 4);

                vmProcess = new VMProcess(kernel, 0, "VirtualMachine", 70, this, vm);

                children->add(vmProcess);
                kernel->addProcess(vmProcess);

                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Supervisor memory") {
                        kernel->releaseResource(element->resource, element);
                        break;
                    }
                }

                ++step;
                break;
            }

            case 6:
                kernel->requestResource(this, "From Interrupt");
                ++step;
                break;

            case 7: {
                if (vmProcess != NULL) {
                    kernel->stopProcess(vmProcess);
                }

                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "From Interrupt") {
                        int *data = static_cast<int*>(element->data);
                        interruptType = data[0];
                        SI = vmProcess->savedRegisters->SI;
                        PI = vmProcess->savedRegisters->PI;

                        delete data;
                        element->data = NULL;

                        Resource *resource = element->resource;

                        ownedRes.erase(
                                remove(ownedRes.begin(), ownedRes.end(), element),
                                ownedRes.end());
                        
                        kernel->transferResource(element->owner, this, element);
                        delete element;
                        kernel->destroyResource(resource);
                        break;
                    }
                }
                step = 9;
                break;
            }

            case 8: {
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Task in drum") {
                        uint32_t *data = static_cast<uint32_t*>(element->data);

                        programSize = data[0];
                        entryPoint = data[1];

                        delete[] data;
                        element->data = NULL;
                        kernel->transferResource(element->owner, this, element);
                        kernel->destroyResource(element->resource);
                        break;
                    }
                }

                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Supervisor memory") {
                        kernel->releaseResource(element->resource, element);
                        break;
                    }
                }

                step = 15;
                break;
            }

            case 9: {
                if (interruptType == 1) {
                    step = 15;
                }
                else if (interruptType == 3){
                    vmProcess->savedRegisters->TI = 10;
                    step = 14;
                }
                else {
                    step = 10;
                }
                vmProcess->savedRegisters->SI = 0;
                vmProcess->savedRegisters->PI = 0;

                break;
            }

            case 10:
                if(SI < 7){
                    kernel->requestResource(this, "Channel device");
                }
                ++step;
                break;

            case 11: {
                uint16_t address = 0;
                if(SI == CPU::GD || SI == CPU::PD || SI == CPU::IN || SI == CPU::OU || SI == CPU::OPEN_FILE){
                    uint16_t instructionAddress = cpu.getPagingAddress(vm->getIC() - 4);

                    address = (ram.getByte(instructionAddress + 2) >= 'A' ?
                            ram.getByte(instructionAddress + 2) - 'A' + 10 :
                            ram.getByte(instructionAddress + 2) - '0') * 16;

                    address += (ram.getByte(instructionAddress + 3) >= 'A' ?
                                ram.getByte(instructionAddress + 3) - 'A' + 10 :
                                ram.getByte(instructionAddress + 3) - '0');
                    address *= 4;
                }
                uint32_t *data = vm->interruptHandler(SI, vmProcess->savedRegisters->R1, vmProcess->savedRegisters->R2, address);
                if(data != NULL){
                    Resource *resource = kernel->createResource(this, "Task for ChannelDevice", 0);
                    ResElement *element = new ResElement;
                    element->data = data;
                    element->sender = this;
                    resource->list->add(element);
                    kernel->allocateResource(resource);
                }
                else{
                    step = 14;
                    break;
                }
                
                ++step;
                break;
            }

            case 12:
                kernel->requestResource(this, "From ChannelDevice");
                ++step;
                break;

            case 13: {
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "From ChannelDevice") {
                        uint32_t *data = static_cast<uint32_t*>(element->data);

                        if(SI == CPU::OPEN_FILE){
                            uint32_t id = data[4];

                            if(id == UINT32_MAX || id >= 16){
                                uint32_t *error = new uint32_t(4);
                                Resource *errorResource = kernel->createResource(this, "Line in memory", 0);
                                ResElement *errorElement = new ResElement;
                                errorElement->data = error;
                                errorResource->list->add(errorElement);
                                kernel->allocateResource(errorResource);
                                
                                vmProcess->savedRegisters->R1 = UINT32_MAX;
                            }
                            else{
                                vm->openFiles[id] = true;
                                vm->filePositions[id] = 0;
                                vmProcess->savedRegisters->R1 = id;
                            }
                        }

                        delete[] data;
                        element->data = NULL;
                        
                        kernel->transferResource(element->owner, this, element);
                        kernel->destroyResource(element->resource);
                        break;
                    }
                }

                ++step;
                break;
            }

            case 14:
                if (vmProcess != NULL) {
                    kernel->startProcess(vmProcess);
                }

                step = 6;
                break;

            case 15:
                if (vmProcess != NULL) {
                    kernel->destroyProcess(vmProcess);
                    vmProcess = NULL;
                }

                if (vm != NULL) {
                    delete vm;
                    vm = NULL;
                }

                ++step;
                break;

            case 16:
                ramManager.unassign(blocks, 17);

                ++step;
                break;

            case 17: {
                Resource *resource = kernel->createResource(this, "Task in drum", 0);
                ResElement *element = new ResElement;
                element->sender = this;
                resource->list->add(element);
                kernel->allocateResource(resource);

                ++step;
                break;
            }

            case 18:
                kernel->requestResource(this, "Nonexistent");
                ++step;
                break;
        }
    }
};

class MainProc : public Process{
    private:
    RamManager &ramManager;
    RAM &ram;
    CPU &cpu;
    HardDrive &hardDrive;
    ChannelDevice &channelDevice;

    public:
    ResElement *task = NULL;
    MainProc(Kernel *kernel, int id, string userName, int priority, Process *parent, 
                RamManager &ramManager, RAM &ram, CPU &cpu, HardDrive &hardDrive, ChannelDevice &channelDevice) 
                : Process(kernel, id, userName, priority, parent), ramManager(ramManager), ram(ram),
                cpu(cpu), hardDrive(hardDrive), channelDevice(channelDevice) {}

    ~MainProc(){

    }

    void executeStep(){
        switch(step){
            case 1: {
                ++step;
                kernel->requestResource(this, "Task in drum");
                break;
            }
            case 2:{
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Task in drum") {
                        task = element;
                        ownedRes.erase(remove(ownedRes.begin(), ownedRes.end(), element), ownedRes.end());
                        break;
                    }
                }

                if(task->data != NULL) step = 3;
                else step = 4;
                break;
            }
            case 3: {
                JobGovernor *jobGovernor = new JobGovernor(kernel, 0, "JobGovernor", 80, this, ramManager, ram, cpu, hardDrive, channelDevice);
                task->owner = jobGovernor;
                jobGovernor->ownedRes.push_back(task);

                children->add(jobGovernor);
                kernel->addProcess(jobGovernor);

                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Supervisor memory") {
                        kernel->transferResource(this, jobGovernor, element);
                        break;
                    }
                }

                step = 1;
                break;
            }
            case 4: {
                kernel->destroyProcess(task->sender);
                delete task;

                step = 1;
                break;
            }
        }
    }
};

class ChannelDeviceProc : public Process{
    private:
    ChannelDevice &channelDevice;
    CPU &cpu;
    Process *currentSender = NULL;

    public:
    ChannelDeviceProc(Kernel *kernel, int id, string userName, int priority, Process *parent, ChannelDevice &channelDevice, CPU &cpu) 
                : Process(kernel, id, userName, priority, parent), channelDevice(channelDevice), cpu(cpu) {}

    ~ChannelDeviceProc(){

    }

    void executeStep(){
        switch(step){
            case 1:
                kernel->requestResource(this, "Task for ChannelDevice");
                ++step;
                break;
            case 2:{
                auto oldMode = cpu.MODE;
                cpu.MODE = CPU::SUPERVISOR;

                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Task for ChannelDevice") {
                        Resource *resource = element->resource;
                        currentSender = element->sender;

                        uint32_t *data = static_cast<uint32_t*>(element->data);
                        
                        channelDevice.SB = data[0];
                        channelDevice.DB = data[1];
                        channelDevice.OF = data[2];
                        channelDevice.SN = data[3];
                        channelDevice.ID = data[4];
                        channelDevice.ST = static_cast<uint8_t>(data[5]);
                        channelDevice.DT = static_cast<uint8_t>(data[6]);
                        
                        cpu.PLR = static_cast<uint16_t>(data[7]);

                        uint8_t instruction[4] = {'X', 'C', 'H', 'G'};
                        cpu.executeInstruction(instruction);
                        
                        kernel->transferResource(element->owner, this, element);
                        kernel->destroyResource(resource);
                        break;
                    }
                }

                cpu.MODE = oldMode;
                ++step;
                break;
            }
            case 3: {
                ResElement *channelResource = NULL;

                for (ResElement *element : currentSender->ownedRes) {
                    if (element->resource->name == "Channel device") {
                        channelResource = element;
                        break;
                    }
                }

                if (channelResource != NULL) {
                    kernel->transferResource(currentSender, this, channelResource);
                    kernel->releaseResource(channelResource->resource, channelResource);
                }

                ++step;
                break;
            }
            case 4: {
                uint32_t *channelDeviceRegisters = new uint32_t[7] {channelDevice.SB, channelDevice.DB, 
                    channelDevice.OF, channelDevice.SN, channelDevice.ID, channelDevice.ST, channelDevice.DT};
                Resource *resource = kernel->createResource(this, "From ChannelDevice", 0);
                ResElement *element = new ResElement;
                element->data = channelDeviceRegisters;
                element->receiver = currentSender;
                resource->list->add(element);
                kernel->allocateResource(resource);

                step = 1;
                break;
            }
        }
    }
};

class Interrupt : public Process{
    public:
    Process *vm = NULL;
    Process *jobGovernor = NULL;
    int interruptType = 0;

    Interrupt(Kernel *kernel, int id, string userName, int priority, Process *parent) 
                : Process(kernel, id, userName, priority, parent) {}

    ~Interrupt(){

    }

    void executeStep(){
        switch(step){
            case 1: {
                ++step;
                kernel->requestResource(this, "Interrupt");
                break;
            }
            case 2:{
                ResElement *element = ownedRes.back();
                vm = element->sender;
                kernel->transferResource(element->owner, this, element);
                kernel->destroyResource(element->resource);

                if(vm->savedRegisters->PI != 0 || vm->savedRegisters->SI == CPU::HALT){
                    interruptType = 1;
                }
                else if(vm->savedRegisters->SI != 0){
                    interruptType = 2;
                }
                else{
                    interruptType = 3;
                }
                ++step;
                break;
            }
            case 3:{
                jobGovernor = vm->parent;
                ++step;
                break;
            }
            case 4: {
                Resource *resource = kernel->createResource(this, "From Interrupt", 0);
                ResElement *element = new ResElement;
                element->sender = this;
                element->receiver = jobGovernor;
                element->data = new int(interruptType);
                resource->list->add(element);
                kernel->allocateResource(resource);

                step = 1;
                break;
            }
        }
    }
};

class PrintLine : public Process{
    private:
    uint32_t code = 0;
    public:
    ResElement *line = NULL;

    PrintLine(Kernel *kernel, int id, string userName, int priority, Process *parent) 
                : Process(kernel, id, userName, priority, parent) {}

    ~PrintLine(){

    }

    void executeStep(){
        switch(step){
            case 1: { 
                ++step;
                kernel->requestResource(this, "Line in memory");
                break;
            }
            case 2: {
                ++step;
                kernel->requestResource(this, "Channel device");
                break;
            }
            case 3: {
                for (ResElement *element : ownedRes){
                    if (element->resource->name == "Line in memory"){
                        uint32_t *data = static_cast<uint32_t*>(element->data);
                        code = *data;
                        delete data;
                        element->data = NULL;
                        ownedRes.erase(remove(ownedRes.begin(), ownedRes.end(), element), ownedRes.end());
                        delete element;
                        break;
                    }
                }
                uint32_t *regs = new uint32_t[8] {code, 0, 0, 0, 0, 0, ChannelDevice::OUTPUT, 0};
                Resource *resource = kernel->createResource(this, "Task for ChannelDevice", 0);
                ResElement *element = new ResElement;
                element->data = regs;
                element->sender = this;
                resource->list->add(element);
                kernel->allocateResource(resource);
                ++step;
                break;
            }
            case 4: {
                ++step;
                kernel->requestResource(this, "From ChannelDevice");
                break;
            }
            case 5:{
                for (ResElement *element : ownedRes){
                    if (element->resource->name == "From ChannelDevice"){
                        Resource *resource = element->resource;
                        delete[] static_cast<uint32_t*>(element->data);
                        element->data = NULL;
                        kernel->transferResource(element->owner, this, element);
                        kernel->destroyResource(resource);
                        break;
                    }
                }
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Line in memory") {
                        kernel->transferResource(element->owner, this, element);
                        kernel->destroyResource(element->resource);
                        break;
                    }
                }
                step = 1;
                break;
            }
        }
    }
};

class Idle : public Process{
    public:
    Idle(Kernel *kernel, int id, string userName, int priority, Process *parent) 
                : Process(kernel, id, userName, priority, parent) {}

    ~Idle(){

    }

    void executeStep(){
        switch(step){
            case 1:
                break;
        }
    }
};

class StartStop : public Process{
    private:
    ChannelDevice &channelDevice;
    CPU &cpu;
    RamManager &ramManager;
    RAM &ram;
    HardDrive &hardDrive;

    public:
    StartStop(Kernel *kernel, int id, string userName, int priority, Process *parent, 
                ChannelDevice &channelDevice, CPU &cpu, RamManager &ramManager, RAM &ram, HardDrive &hardDrive) 
                : Process(kernel, id, userName, priority, parent), channelDevice(channelDevice), cpu(cpu),
                ramManager(ramManager), ram(ram), hardDrive(hardDrive) {}

    ~StartStop(){

    }

    void executeStep(){
        switch(step){
            case 1:
                kernel->createResource(this, "From user interface", 0);
                kernel->createResource(this, "Supervisor memory", 1);
                kernel->createResource(this, "Channel device", 1);
                ++step;
                break;
            case 2: {
                ReadFromInterface *readFromInterface = new ReadFromInterface(kernel, 0, "ReadFromInterface", 99, this);
                children->add(readFromInterface);
                kernel->addProcess(readFromInterface);

                JCL *jcl = new JCL(kernel, 0, "JCL", 99, this, ram);
                children->add(jcl);
                kernel->addProcess(jcl);
                
                ChannelDeviceProc *channelDeviceProc = new ChannelDeviceProc(kernel, 0, "ChannelDevice", 99, this, channelDevice, cpu);
                children->add(channelDeviceProc);
                kernel->addProcess(channelDeviceProc);

                MainProc *mainProc = new MainProc(kernel, 0, "MainProc", 99, this, ramManager, ram, cpu, hardDrive, channelDevice);
                children->add(mainProc);
                kernel->addProcess(mainProc);

                Interrupt *interrupt = new Interrupt(kernel, 0, "Interrupt", 99, this);
                children->add(interrupt);
                kernel->addProcess(interrupt);

                PrintLine *printLine = new PrintLine(kernel, 0, "PrintLine", 99, this);
                children->add(printLine);
                kernel->addProcess(printLine);

                Idle *idle = new Idle(kernel, 0, "Idle", 1, this);
                children->add(idle);
                kernel->addProcess(idle);

                ++step;
                break;
            }
            case 3:
                kernel->requestResource(this, "MOS end");
                ++step;
                break;
            case 4:
                delete ownedRes.back();
                ownedRes.pop_back();

                while(!children->processes.empty()){
                    kernel->destroyProcess(children->processes.back());
                }
                ++step;
                break;
            case 5:
                while(!createdRes.empty()){
                    kernel->destroyResource(createdRes.back());
                }
                kernel->destroyProcess(this);
                break;

        }
    }
};