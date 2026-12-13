#include <vector>
#include <string>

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

    Process(Kernel *kernel, int id, string userName, int priority, Process *parent)
            : kernel(kernel), id(id), userName(userName), priority(priority), parent(parent) {
        state = READY;
        step = 0;

        list = NULL;
        savedRegisters = NULL;
        processor = NULL;

        children = new ProcessList(kernel);
    }

    virtual ~Process() = default;
    virtual void executeStep() {}
};

class ProcessList{
    public:
    Kernel *kernel = NULL;
    int count;
    vector<Process*> processes;

    ProcessListProcessList(Kernel *kernel) : kernel(kernel) {
        count = 0;
    }

    void add(Process *process) {
        Process* current = processes.begin();

        while (current != processes.end() && (*current)->priority >= process->priority) {
            ++current;
        }

        processes.insert(current, process);
        ++count;
        process->list = this;
    }

    void remove(Process *process) {
        Process* index = find(processes.begin(), processes.end(), process);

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

    KernelKernel(CPU *realMachine) : realMachine(realMachine) {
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

    void destroyProcessdestroyProcess(Process *process) {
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
            vector<ProcessList*> waiting = process->waitingFor->waitingProc;

            waiting->erase(remove(waiting.begin(), waiting.end(), process), waiting.end());
        }

        while (!process->ownedRes.empty()) {
            ResElement *element = process->ownedRes.back();
            process->ownedRes.pop_back();

            if (element->elementList != NULL) {
                releaseResource(element->elementList->resource, element);
            }
        }

        if (process->parent != NULL)
            process->parent->children->remove(process);

        if (process->list != NULL)
            process->list->remove(process);

        readyProc->remove(process);
        runProc->remove(process);
        blockedProc->remove(process);

        if (currentProcess == process)
            currentProcess = NULL;

        delete process->children;
        delete process;
    }

    void schedule(){
        Process *cur = currentProcess;

        // cpu -> proceso registrai
        if(cur != NULL) {
            cur->savedRegisters->save(realMachine);
            runProc->remove(cur);

        //taip
        if(cur->state == BLOCK) {
            blockedProc->add(cur);
            }
        //ne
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
        next->savedRegisters->load(RealMachine);
        runProc->add(next);
        currentProcess = next;
    }


    void stopProcess(Process *process);
    void activateProcess(Process *process);

    Resource* createResource(Process *creator, string name, int initialElements = 0);

    void destroyResource(Resource *resource);
    bool requestResource(Process *process, Resource *resource, int amount = 1);

    void releaseResource(Resource *resource, ResElement *element);

    void allocateResource(Resource *resource);
    void schedule();
};