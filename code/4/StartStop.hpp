#include "Processes.hpp"
// not connected to any FILE!!!!
// AI is stupid and so am i >:(

class StartStop: public Process{
    public:
    STartSTop(Kernel *kernel) : Process(kernel, 0, "StartStop", 100, NULL){}

    void executeStep() override{
        switch(step){
            case 0:
                kernel->createResource(this, "MOS end", 0);
                kernel->createResource(this, "from user link", 0);
                kernel->createResource(this, "supervizion memory", 1);
                kernel->createResource(this, "task in supervizion", 0);
                kernel->createResource(this, "line memory", 0);
                kernel->createResource(this, "task channel", 1);
                kernel->createResource(this, "task bottom", 0);
                kernel->createResource(this, "user memory", 1);
                kernel->createResource(this, "from interrupt", 0);
                kernel->createResource(this, "nonexistant", 0);
                kernel->createResource(this, "severance", 0);
                step = 1;
                break;

            case 1: //TODO: CHANGE PRIORITIES!!!
                kernel->createProcess("ReadFromInterface", 90, this);
                kernel->createProcess("JCL", 90, this);
                kernel->createProcess("ChannelDevice", 95, this);
                kernel->createProcess("MainProc", 85, this);
                kernel->createProcess("Interrupt", 95, this);
                kernel->createProcess("PrintLine", 90, this);
                step = 2;
                break;

            case 2:
                step = 3;
                kernel->requestResource(this, kernel->resources->find("MOS end"), 1);
                break;
            
            case 3: //block MOS end
                delete ownedRes.back();
                ownedRes.pop_back();

                while(!children->processes.empty()){
                    kernel->destroyProcess(children-processes.back());
                }
                step = 4;
                break;
            
            case 4: //resource deletion
                while(!createdRes.empty()){kernel->destroyResource(createdRes.back());
                }
                kernel->destroyProcess(this);
                break;
        }
    }
};