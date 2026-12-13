#include "Processes.hpp"

class ReadFromInterface : public Process{
    public:
    ReadFromInterface(Kernel *kernel, int id, string userName, int priority, Process *parent) 
                : Process(kernel, id, userName, priority, parent) {}

    ~ReadFromInterface(){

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
    Interrupt(Kernel *kernel, int id, string userName, int priority, Process *parent) 
                : Process(kernel, id, userName, priority, parent) {}

    ~Interrupt(){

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

class PrintLine : public Process{
    public:
    PrintLine(Kernel *kernel, int id, string userName, int priority, Process *parent) 
                : Process(kernel, id, userName, priority, parent) {}

    ~PrintLine(){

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
                kernel->createResource(this, "Supervisor memory", 0);
                kernel->createResource(this, "Channel device", 0);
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
            case 3: // requestResource probably needs to be remade because "MOS end" doesn't exist yet, waitingFor needs to be a string then.
                kernel->requestResource(this, kernel->resources->find("MOS end"), 1);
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