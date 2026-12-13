#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>
#include "Resources.hpp"

using namespace std;

class CPU;
class SavedRegisters;
class Process;
class ProcessList;
class Kernel;
class Resource;
class ResourceList;
class ElementList;
class ResElement;

enum ProcessState {RUN, READY, BLOCK, READYSTOP, BLOCKSTOP};

class SavedRegisters {
public:
    uint16_t IC = 0;
    uint32_t R1 = 0;
    uint32_t R2 = 0;
    uint8_t SF = 0;
    uint8_t MODE = 0;
    uint16_t PLR = 0;
    uint8_t PI = 0;
    uint8_t SI = 0;
    uint8_t TI = 0;

    void save(CPU *cpu) {
        IC = cpu->IC;
        R1 = cpu->R1;
        R2 = cpu->R2;
        SF = cpu->SF;
        MODE = cpu->MODE;
        PLR = cpu->PLR;
        PI = cpu->PI;
        SI = cpu->SI;
        TI = cpu->TI;
    }
    void load(CPU *cpu) {
        cpu->IC = IC;
        cpu->R1 = R1;
        cpu->R2 = R2;
        cpu->SF = SF;
        cpu->MODE = MODE;
        cpu->PLR = PLR;
        cpu->PI = PI;
        cpu->SI = SI;
        cpu->TI = TI;
    }
};

class Process{
    public:
    ProcessList *list;
    int id = 0;
    SavedRegisters *savedRegisters;
    CPU *processor;
    vector<Resource*> createdRes;
    vector<ResElement*> ownedRes;
    ProcessState state;
    int priority = 1;
    Process *parent = NULL;
    ProcessList *children = NULL;
    Kernel *kernel = NULL;
    string userName;
    int step;

    Resource *waitingFor = nullptr;
    int requestedCount = 0;

    Process(Kernel *kernel, int id, string userName, int priority, Process *parent);

    virtual ~Process() {
        delete savedRegisters;
    }

    virtual void executeStep() {}
};

class ProcessList{
    public:
    Kernel *kernel = NULL;
    int count;
    vector<Process*> processes;

    ProcessList(Kernel *kernel) : kernel(kernel) {
        count = 0;
    }

    void add(Process *process) {
        auto current = processes.begin();

        while (current != processes.end() && (*current)->priority >= process->priority) {
            ++current;
        }

        processes.insert(current, process);
        ++count;
        process->list = this;
    }

    void remove(Process *process) {
        auto index = std::find(processes.begin(), processes.end(), process);

        if (index != processes.end()) {
            processes.erase(index);
            --count;
            process->list = NULL;
        }
    }

    Process* find(int id){
        for (Process *process : processes) {
            if (process->id == id)
                return process;
        }

        return NULL;
    }
};

Process::Process(Kernel *kernel, int id, string userName, int priority, Process *parent)
            : kernel(kernel), id(id), userName(userName), priority(priority), parent(parent) {
    state = READY;
    step = 1;

    list = NULL;
    savedRegisters = new SavedRegisters();
    processor = NULL;

    children = new ProcessList(kernel);
}

class Kernel{
    public:
    ProcessList *processes = NULL;
    ResourceList *resources = NULL;
    ProcessList *readyProc = NULL;
    ProcessList *runProc = NULL;
    CPU *realMachine = NULL;

    ProcessList *blockedProc = NULL;
    Process *currentProcess = NULL;

    int nextProcessID = 1;
    int nextResourceID = 1;

    Kernel(CPU *realMachine) : realMachine(realMachine) {
        processes = new ProcessList(this);
        resources = new ResourceList(this);
        readyProc = new ProcessList(this);
        runProc = new ProcessList(this);
        blockedProc = new ProcessList(this);
    }

    Process* createProcess(string name, int priority, Process *parent) {
        Process *process = new Process(this, nextProcessID, name, priority, parent);
        ++nextProcessID;

        processes->add(process);
        readyProc->add(process);

        if (parent != nullptr)
            parent->children->add(process);

        return process;
    }

    void addProcess(Process *process) {
        if (process == NULL) {
            return;
        }

        processes->add(process);
        readyProc->add(process);
    }

    void destroyProcess(Process *process) {
        if (process == NULL){
            return;
        }

        while (!process->children->processes.empty()) {
            destroyProcess(process->children->processes.back());
        }

        while (!process->createdRes.empty()) {
            destroyResource(process->createdRes.back());
        }

        if (process->waitingFor != NULL) {
            vector<Process*> &waiting = process->waitingFor->waitingProc;

            waiting.erase(remove(waiting.begin(), waiting.end(), process), waiting.end());
        }

        while (!process->ownedRes.empty()) {
            ResElement *element = process->ownedRes.back();
            releaseResource(element->resource, element);
        }

        if (process->parent != NULL){
            process->parent->children->remove(process);
        }

        if (process->list != NULL){
            process->list->remove(process);
        }

        readyProc->remove(process);
        runProc->remove(process);
        blockedProc->remove(process);

        if (currentProcess == process){
            currentProcess = NULL;
        }

        delete process->children;
        delete process;
    }

    void stopProcess(Process *process) {
        if (process == NULL) {
            return;
        }

        if (process->state == READY) {
            readyProc->remove(process);
            process->state = READYSTOP;
        }
        else if (process->state == BLOCK) {
            blockedProc->remove(process);
            process->state = BLOCKSTOP;
        }
        else if (process->state == RUN) {
            process->savedRegisters->save(realMachine);
            runProc->remove(process);
            process->state = READYSTOP;
        }

        if (currentProcess == process) {
            currentProcess = NULL;
        }

        schedule();
    }

    void startProcess(Process *process) {
        if (process == NULL) {
            return;
        }

        if (process->state == READYSTOP) {
            process->state = READY;
            readyProc->add(process);
        }
        else if (process->state == BLOCKSTOP) {
            process->state = BLOCK;
            blockedProc->add(process);
        }

        schedule();
    }

    Resource* createResource(Process *creator, string name, int initialElements) {
        Resource *resource = new Resource;

        resource->id = nextResourceID;
        ++nextResourceID;
        resource->name = name;
        resource->creator = creator;
        resource->kernel = this;

        resource->list = new ElementList;
        resource->list->resource = resource;

        resources->add(resource);

        if (creator != NULL)
            creator->createdRes.push_back(resource);

        for (int i = 0; i < initialElements; ++i) {
            ResElement *element = new ResElement;
            resource->list->add(element);
        }

        return resource;
    }

    void destroyResource(Resource *resource) {
        if (resource == NULL) {
            return;
        }

        for (Process *process : resource->waitingProc) {
            if (process->state == BLOCK) {
                blockedProc->remove(process);
                process->state = READY;
                readyProc->add(process);
            }
            else if (process->state == BLOCKSTOP) {
                process->state = READYSTOP;
            }

            process->waitingFor = NULL;
            process->requestedCount = 0;
        }

        resource->waitingProc.clear();

        for (ResElement *element : resource->list->element) {
            delete element;
        }

        resource->list->element.clear();

        if (resource->creator != NULL) {
            vector<Resource*> &created = resource->creator->createdRes;

            created.erase(remove(created.begin(), created.end(), resource), created.end());
        }

        resources->remove(resource);

        delete resource->list;
        delete resource;

        schedule();
    }

    bool requestResource(Process *process, Resource *resource, int amount) {
        if (process == NULL || resource == NULL || amount <= 0) {
            return false;
        }

        if (resource->list->count >= amount) {
            vector<ResElement*> selected;

            for (ResElement *element : resource->list->element) {
                if (element->receiver == NULL || element->receiver == process) {
                    selected.push_back(element);

                    if (selected.size() == amount) {
                        break;
                    }
                }
            }

            if (selected.size() == amount) {
                for (ResElement *element : selected) {
                    resource->list->element.erase(
                        remove(resource->list->element.begin(),
                            resource->list->element.end(), element),
                        resource->list->element.end()
                    );

                    resource->list->count--;

                    element->elementList = NULL;
                    element->owner = process;

                    process->ownedRes.push_back(element);
                }

                return true;
            }
        }

        process->waitingFor = resource;
        process->requestedCount = amount;
        process->state = BLOCK;

        if (process->list != nullptr) {
            process->list->remove(process);
        }

        if (process != currentProcess) {
            if (process->list != NULL) {
                process->list->remove(process);
            }

            blockedProc->add(process);
        }

        auto current = resource->waitingProc.begin();

        while (current != resource->waitingProc.end() && (*current)->priority >= process->priority) {
            ++current;
        }

        resource->waitingProc.insert(current, process);

        schedule();

        return false;
    }

    void releaseResource(Resource *resource, ResElement *element) {
        if (resource == NULL || element == NULL) {
            return;
        }

        if (element->owner != NULL) {
            vector<ResElement*> &owned = element->owner->ownedRes;

            owned.erase(remove(owned.begin(), owned.end(), element), owned.end());
        }

        element->owner = NULL;

        resource->list->add(element);

        allocateResource(resource);
    }

    void allocateResource(Resource *resource) {
        int i = 0;
        bool allocated = false;

        while (i < resource->waitingProc.size()) {
            Process *process = resource->waitingProc[i];

            if (resource->list->count < process->requestedCount) {
                ++i;
            }
            else{
                vector<ResElement*> selected;

                for (ResElement *element : resource->list->element) {
                    if (element->receiver == NULL || element->receiver == process) {
                        selected.push_back(element);

                        if (selected.size() == process->requestedCount){
                            break;
                        }
                    }
                }

                if (selected.size() < process->requestedCount) {
                    i++;
                }
                else{
                    for (ResElement *element : selected) {
                        resource->list->element.erase(remove(resource->list->element.begin(),
                                resource->list->element.end(), element), resource->list->element.end());

                        resource->list->count--;

                        element->elementList = NULL;
                        element->owner = process;

                        process->ownedRes.push_back(element);
                    }

                    resource->waitingProc.erase(resource->waitingProc.begin() + i);

                    process->waitingFor = NULL;
                    process->requestedCount = 0;

                    if (process->state == BLOCK) {
                        blockedProc->remove(process);
                        process->state = READY;
                        readyProc->add(process);
                    }
                    else if (process->state == BLOCKSTOP) {
                        process->state = READYSTOP;
                    }

                    allocated = true;
                }
            }
        }

        if (allocated) {
            schedule();
        }
    }

    void schedule(){
        Process *cur = currentProcess;

        if(cur != NULL) {
            cur->savedRegisters->save(realMachine);
            runProc->remove(cur);

            if(cur->state == BLOCK) {
                blockedProc->add(cur);
            }

            else if(cur->state == RUN){
                cur->state = READY;
                readyProc->add(cur);
            }
        }

        if(readyProc->count == 0){
            currentProcess = NULL;
            return;
        }

        Process *next = readyProc->processes[0];
        readyProc->remove(next);
        next->state = RUN;
        next->savedRegisters->load(realMachine);
        runProc->add(next);
        currentProcess = next;
    }
};