#include "Processes.hpp"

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
                        kernel->releaseResource(element->resource, element);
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
                Resource *resource = kernel->createResource(this, "Task for ChannelDevice");
                ResElement *element = new ResElement;
                element->data = channelDeviceRegisters;
                resource->list->add(element);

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
                Resource *resource = kernel->createResource(this, "Task for ChannelDevice");
                ResElement *element = new ResElement;
                element->data = channelDeviceRegisters;
                resource->list->add(element);

                ++step;
                break;
            }
            case 9:
                kernel->requestResource(this, "From ChannelDevice");
                ++step;
                break;
            case 10:
                for (ResElement *element : ownedRes) {
                    if (element->resource->name == "From ChannelDevice") {
                        Resource *resource = element->resource;
                        kernel->destroyResource(resource);
                        break;
                    }
                }

                kernel->createResource(this, "Task in supervisor memory", 1);
                step = 1;
                break;
            case 11:
                kernel->createResource(this, "MOS end", 1);
                step = 1;
                break;
        }
    }
}

class JCL : public Process{
    public:
    JCL(Kernel *kernel, int id, string userName, int priority, Process *parent) 
                : Process(kernel, id, userName, priority, parent) {}

    ~JCL(){

    }

    void executeStep(){
        switch(step){
            case 1:
                break;
            case 2:
                break;
        }
    }
}

class MainProc : public Process{
    public:
    MainProc(Kernel *kernel, int id, string userName, int priority, Process *parent) 
                : Process(kernel, id, userName, priority, parent) {}

    ~MainProc(){

    }

    void executeStep(){
        switch(step){
            case 1:
                break;
            case 2:
                break;
        }
    }
}

class JobGovernor : public Process{
    public:
    JobGovernor(Kernel *kernel, int id, string userName, int priority, Process *parent) 
                : Process(kernel, id, userName, priority, parent) {}

    ~JobGovernor(){

    }

    void executeStep(){
        switch(step){
            case 1:
                break;
            case 2:
                break;
        }
    }
}

class ChannelDevice : public Process{
    public:
    ChannelDevice(Kernel *kernel, int id, string userName, int priority, Process *parent) 
                : Process(kernel, id, userName, priority, parent) {}

    ~ChannelDevice(){

    }

    void executeStep(){
        switch(step){
            case 1:
                break;
            case 2:
                break;
        }
    }
}

class VirtualMachine : public Process{
    public:
    VirtualMachine(Kernel *kernel, int id, string userName, int priority, Process *parent) 
                : Process(kernel, id, userName, priority, parent) {}

    ~VirtualMachine(){

    }

    void executeStep(){
        switch(step){
            case 1:
                break;
            case 2:
                break;
        }
    }
}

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
}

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
                ResElement line = ownedRes.back();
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


class StartStop : public Process{
    public:
    StartStop(Kernel *kernel, int id, string userName, int priority, Process *parent) 
                : Process(kernel, id, userName, priority, parent) {}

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
            case 2:
                ReadFromInterface *readFromInterface = new ReadFromInterface(kernel, 0, "ReadFromInterface", 99, this);
                children->add(readFromInterface);
                kernel->addProcess(readFromInterface);

                JCL *jcl = new JCL(kernel, 0, "JCL", 99, this);
                children->add(jcl);
                kernel->addProcess(jcl);
                
                ChannelDevice *channelDevice = new ChannelDevice(kernel, 0, "ChannelDevice", 99, this);
                children->add(channelDevice);
                kernel->addProcess(channelDevice);

                MainProc *mainProc = new MainProc(kernel, 0, "MainProc", 99, this);
                children->add(mainProc);
                kernel->addProcess(mainProc);

                Interrupt *interrupt = new Interrupt(kernel, 0, "MainProc", 99, this);
                children->add(interrupt);
                kernel->addProcess(interrupt);

                PrintLine *printLine = new PrintLine(kernel, 0, "MainProc", 99, this);
                children->add(printLine);
                kernel->addProcess(printLine);

                ++step;
                break;
            case 3:
                kernel->requestResource(this, "MOS end");
                ++step;
                break;
            case 4:
                delete ownedRes.back();
                ownedRes.pop_back();

                while(!children->processes.empty()){
                    kernel->destroyProcess(children-processes.back());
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
}