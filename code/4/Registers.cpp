#include <vector>
using namespace std;

class Process;
class ProcessList;
class IntegerList;
class Kernel;
class ResourceList;
class Resource;
class ElementList;
class ResElement;
class List;

class Resource{
    public:
    int id;
    Process *creator;
    ElementList *list;
    ProcessList *waitingProc;
    IntegerList *waitingCount;
    Kernel *kernel;
    ResourceList *resourceList;
    List *waitingProcPoint;
};

class ResourceList{
    public:
    int count;
    Kernel *kernel;
    vector<Resource*> resources;
};

class ResElement{
    public:
    ElementList *elementList;
    Process *receiver;
    Process *sender;
    bool retList;
};

class ElementList{
    public:
    Resource *resource;
    int count;
    vector<ResElement*> element;
};