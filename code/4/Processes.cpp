#include <iomanip>
#include <iostream>

using namespace std;

class CPU;
class Process;
class ProcessList;
class Kernel;
class ResourceList;
class ElementList;

enum ProcessState {RUN, READY, BLOCK, READYSTOP, BLOCKSTOP};

class Process{
    public:
    ProcessList *list;
    int id;
    SavedRegisters *savedRegisters;
    CPU *processor;
    ResourceList *createdRes;
    ElementList *ownedRes;
    ProcessState state;
    int priority;
    Process *parent;
    ProcessList *children;
    Kernel *kernel;
    string userName;
    int step;
};

class ProcessList{
    public:
    Kernel *kernel;
    int count;
    vector<Process*> processes;
};

class Kernel{
    public:
    ProcessList *processes;
    ResourceList *resources;
    ProcessList *readyProc;
    ProcessList *runProc;
    CPU *realMachine;
};