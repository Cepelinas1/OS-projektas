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
                    cout << "Type the name of a program: ";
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

                uint32_t *channelDeviceRegisters = new uint32_t[7] {name1, name2, 0, 0, 0, 0, ChannelDevice::DRIVE};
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

                        kernel->destroyResource(resource);
                        break;
                    }
                }

                kernel->requestResource(this, "Channel device");
                ++step;
                break;
            case 8: {
                uint32_t *channelDeviceRegisters = new uint32_t[7] {0, 0, 0, currentFileSize, currentFileID, ChannelDevice::DRIVE, ChannelDevice::SUPERVISORMEM};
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
                string *message = new string(
                    "Trūksta pirmos instrukcijos adreso vartotojo programoje"
                );

                Resource *resource = kernel->createResource(this, "Line in memory");
                ResElement *element = new ResElement;
                element->data = message;
                resource->list->add(element);

                step = 6;
                break;
            }

            case 6:
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Task in supervisor memory") {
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

                Resource *resource = kernel->createResource(this, "Task in drum");
                ResElement *element = new ResElement;
                element->data = data;
                resource->list->add(element);

                step = 1;
                break;
            }

            case 13:
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Task in supervisor memory") {
                        kernel->releaseResource(element->resource, element);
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

    public:
    VMProcess(Kernel *kernel, int id, string userName, int priority, Process *parent, VirtualMachine *vm) 
                : Process(kernel, id, userName, priority, parent), vm(vm) {}

    ~VMProcess(){

    }

    void executeStep(){
        CPU *cpu = kernel->realMachine;
        switch(step){
            case 1:{
                cpu->MODE = CPU::USER;
                ++step;
                break;
        }
            case 2:{
                vm->run();
                if(cpu->PI + cpu->SI > 0 || cpu->TI == 0){
                    ++step;
                }
                break;
            }
            case 3: {
                ResElement *element = new ResElement;
                element->sender = this;
                step = 1;
                kernel->releaseResource(kernel->resources->find("Interrupt"), element);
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

    void transferSupervisorMemory() {
        Process *readProcess = NULL;

        for (Process *process : parent->parent->children->processes) {
            if (process->userName == "ReadFromInterface") {
                readProcess = process;
                break;
            }
        }

        if (readProcess != NULL) {
            for (ResElement *element : readProcess->ownedRes) {
                if (element->resource->name == "Supervisor memory") {
                    kernel->transferResource(readProcess, this, element);
                    break;
                }
            }
        }
    }

    void releaseUserMemory() {
        ramManager.unassign(blocks, 17);
    }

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
                // Read the validated program information.
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Task in drum") {
                        uint32_t *data = static_cast<uint32_t*>(element->data);

                        programSize = data[0];
                        entryPoint = data[1];

                        delete[] data;
                        element->data = NULL;

                        kernel->releaseResource(element->resource, element);
                        break;
                    }
                }

                // Transfer the supervisor-memory reservation to this process.
                transferSupervisorMemory();

                // Ask ChannelDevice to copy the program into user memory.
                uint32_t *data = new uint32_t[7] {
                    4,                  // SB: supervisor memory address
                    0,                  // DB: user memory address
                    0,                  // OF
                    programSize - 4,    // SN: program size without header
                    0,                  // ID
                    ChannelDevice::SUPERVISORMEM,
                    ChannelDevice::USERMEM
                };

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

            case 4: {cout<<"\nGOT HERE DUMBASS\n";
                // Consume the ChannelDevice response.
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "From ChannelDevice") {
                        Resource *resource = element->resource;

                        uint32_t *data = static_cast<uint32_t*>(element->data);
                        delete[] data;
                        element->data = NULL;

                        kernel->destroyResource(resource);
                        break;
                    }
                }

                // Allocate the page-table block and all 16 user-memory blocks.
                if (!ramManager.assign(blocks, 17)) {
                    cout << "Not enough physical memory for VM." << endl;
                    step = 15;
                }
                else {
                    ++step;
                }
                break;
            }

            case 5: {
                // Create the actual virtual machine.
                vm = new VirtualMachine(cpu, ram, blocks, hardDrive, channelDevice);
                vm->setIC(entryPoint * 4);

                // Create the simulated OS process for the VM.
                vmProcess = new VMProcess(kernel, 0, "VirtualMachine", 70, this, vm);

                children->add(vmProcess);
                kernel->addProcess(vmProcess);

                ++step;
                break;
            }

            case 6:
                kernel->requestResource(this, "From interrupt");
                ++step;
                break;

            case 7:
                // Stop the VM while its interrupt is being handled.
                if (vmProcess != NULL) {
                    vmProcess->state = BLOCK;
                }

                ++step;
                break;

            case 8:
                if (vm->halted || interruptType == 1) {
                    step = 15;
                }
                else {
                    step = 9;
                }
                break;

            case 9: {
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "From interrupt") {
                        int *data = static_cast<int*>(element->data);
                        interruptType = *data;

                        delete data;
                        element->data = NULL;

                        kernel->destroyResource(element->resource);
                        break;
                    }
                }

                ++step;
                break;
            }

            case 10:
                kernel->requestResource(this, "Channel device");
                ++step;
                break;

            case 11:
                // The interrupt handler prepares the ChannelDevice request.
                // The actual request must be supplied by the interrupt handler.
                ++step;
                break;

            case 12:
                kernel->requestResource(this, "From ChannelDevice");
                ++step;
                break;

            case 13:
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "From ChannelDevice") {
                        uint32_t *data = static_cast<uint32_t*>(element->data);

                        delete[] data;
                        element->data = NULL;

                        kernel->destroyResource(element->resource);
                        break;
                    }
                }

                ++step;
                break;

            case 14:
                if (vmProcess != NULL) {
                    vmProcess->state = READY;
                    kernel->readyProc->add(vmProcess);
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
                releaseUserMemory();

                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "Supervisor memory") {
                        kernel->releaseResource(element->resource, element);
                        break;
                    }
                }

                ++step;
                break;

            case 17: {
                Resource *resource = kernel->createResource(this, "Task in drum", 0);
                ResElement *element = new ResElement;
                element->sender = this;
                resource->list->add(element);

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
                task = ownedRes.back();
                ownedRes.pop_back();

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

                        uint8_t instruction[4] = {'X', 'C', 'H', 'G'};
                        cpu.executeInstruction(instruction);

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
                ownedRes.pop_back();
                vm = element->sender;
                delete element;

                if(vm->savedRegisters->PI != 0){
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
                ResElement *element = new ResElement;
                element->sender = this;
                element->receiver = jobGovernor;
                element->data = new int(interruptType);

                step = 1;
                kernel->releaseResource(kernel->resources->find("From interrupt"), element);
                break;
            }
        }
    }
};

class PrintLine : public Process{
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
                ResElement *line = ownedRes.back();
                ownedRes.pop_back();

                string *text = (string*)line->data;
                cout << *text << endl;

                delete text;
                delete line;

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

    void executeStep(){//cout<<"\nI'M IDLE\n";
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