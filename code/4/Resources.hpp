#pragma once

#include <string>
#include <vector>
#include <algorithm>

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
    int id = 0;
    string name;
    Process *creator = NULL;
    ElementList *list = NULL;
    vector<Process*> waitingProc;
    Kernel *kernel = NULL;
    ResourceList *resourceList = NULL;
};

class ResourceList{
    public:
    int count;
    Kernel *kernel = NULL;
    vector<Resource*> resources;

    ResourceList(Kernel *kernel) : kernel(kernel) {
        count = 0;
    }

    void add(Resource *resource) {
        resources.push_back(resource);
        count++;
        resource->resourceList = this;
    }

    void remove(Resource *resource) {
        auto index = std::find(resources.begin(), resources.end(), resource);

        if (index != resources.end()) {
            resources.erase(index);
            --count;
            resource->resourceList = NULL;
        }
    }

    Resource* find(string name) {
        for (Resource *resource : resources) {
            if (resource->name == name)
                return resource;
        }

        return NULL;
    }
};

class ResElement{
    public:
    ElementList *elementList = NULL;
    Process *receiver = NULL;
    Process *sender = NULL;
    bool retList = false;

    void *data = NULL;
    Resource *resource = NULL;
    Process *owner = NULL;
};

class ElementList{
    public:
    Resource *resource = NULL;
    int count = 0;
    vector<ResElement*> element;

    void add(ResElement *resElement) {
        element.push_back(resElement);
        ++count;
        resElement->elementList = this;
        resElement->resource = resource;
    }
    
    ResElement* take(){
        if (element.empty())
            return NULL;

        ResElement *resElement = element.front();

        element.erase(element.begin());
        --count;

        resElement->elementList = NULL;

        return resElement;
    }
};