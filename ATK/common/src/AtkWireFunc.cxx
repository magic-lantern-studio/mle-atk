/** @defgroup MleATK Magic Lantern Authoring Toolkit */

/**
 * @file AtkWireFunc.cxx
 * @ingroup MleATK
 *
 * This file contains utilities for managing functions that
 * send and recieve messages over a wire.
 */

// COPYRIGHT_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2015-2025 Wizzer Works
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//
//  For information concerning this source code, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END

#if defined(_WINDOWS)
#include <windows.h>
#endif
#include <stdlib.h>
#include <string.h>
#include <set>
#include <string>

//#include <mle/types.h>
#include <mle/MleDsoLoader.h>
#include <mle/mlDebug.h>

#if defined(__linux__) || defined(__APPLE__)
#include <dlfcn.h>
#endif

#include "mle/AtkWireFunc.h"

#include "mle/AtkWired.h"
#include "mle/AtkWire.h"
#include "mle/AtkWireMsg.h"

AtkCreateWireFuncArray AtkWireFunc::g_wireFuncs;
AtkCreateWireFuncArray AtkWireFunc::g_recvWireFuncs;

#if defined(__linux__) || defined(__APPLE__)
#define WIRE_FUNC_DSO_PATH "/opt/MagicLantern/plug-ins/wirefuncs"
#else
#define WIRE_FUNC_DSO_PATH "C:\\Program Files\\MagicLantern\\plug-ins\\wirefuncs"
#endif


// Load the module at path and register what it holds, with its entry point
// (see ATK_WIREFUNC_MODULE). A module is registered once and stays loaded,
// because the registry points into it. Returns false, and why, if it cannot.
static bool loadModule(const std::string& path, std::string& why)
{
    static std::set<void*> registered;
    void (*initClass)(void);

#if defined(_WINDOWS)
    HMODULE handle = LoadLibraryA(path.c_str());
    if (!handle)
	{
		why = "error " + std::to_string(GetLastError());
		return false;
    }
    initClass = (void (*)(void)) GetProcAddress(handle, "initClass");
#else
    void* handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!handle)
	{
		why = dlerror();
		return false;
    }
    initClass = (void (*)(void)) dlsym(handle, "initClass");
#endif
    if (!initClass)
	{
		why = "no initClass entry point";
		return false;
    }
    if (registered.insert((void*) handle).second) (*initClass)();
    return true;
}

// Look for the module of a class in the directories of MLE_WIREFUNC_PATH, and
// then in the installed directory.
static bool loadWireFuncModule(const std::string& className)
{
#if defined(_WINDOWS)
    const char separator = ';';
    const std::string file = "\\" + className + ".dll";
#else
    const char separator = ':';
    const std::string file = "/" + className + ".so";
#endif
    const char* env = getenv("MLE_WIREFUNC_PATH");
    std::string path = env ? std::string(env) + separator : std::string();
    path += WIRE_FUNC_DSO_PATH;

    std::string why;
    size_t start = 0;
    while (start <= path.size())
	{
		size_t end = path.find(separator, start);
		if (end == std::string::npos) end = path.size();
		if (end > start)
		{
			std::string module = path.substr(start, end - start) + file;
			if (loadModule(module, why)) return true;
			printf("WIREFUNC: %s: %s\n", module.c_str(), why.c_str());
		}
		start = end + 1;
    }
    return false;
}

AtkWireFunc::AtkWireFunc()
{
    m_name = 0;
    m_sendSynced = 0;
    m_recvCB=0;
    m_recvData=0;
}

AtkWireFunc::~AtkWireFunc()
{
}

AtkWireFunc*
AtkWireFunc::find(const char* msgName, int recv)
{
    // First search through array.
    AtkWireFunc* wireFunc = findInArray(msgName, recv);
    if (wireFunc) return(wireFunc);

    // The name comes from the other end of the wire and becomes part of a
    // file name: it must not lead out of the directory of the modules.
    if (strchr(msgName, '/') || strchr(msgName, '\\')) return(NULL);

    // Get the class name and load its module.
    std::string className = std::string("Mle") + msgName + "WireFunc";
    if (!loadWireFuncModule(className))
	{
		printf("WIREFUNC ERROR: could not load wirefunc class: %s\n", className.c_str());
		return(NULL);
    }

	MLE_DEBUG_CAT("ATK",
		printf("WIREFUNC: Loaded wirefunc class from DSO: %s  for %s array\n", className.c_str(), recv ? "RECV": "NORMAL");
	);

    // search through array again
    wireFunc = findInArray(msgName, recv);
    if (wireFunc) return(wireFunc);

    // error
    printf("WIREFUNC ERROR: could not find wirefunc class (but loaded dso): %s\n", className.c_str());
    return(NULL);
}

AtkWireFunc*
AtkWireFunc::findInArray(const char* name, int recv)
{
    int len = (recv) ? g_recvWireFuncs.getLength() : g_wireFuncs.getLength();
    for (int i=0; i<len; i++)
	{
        struct AtkCreateWireFunc* cwf = (recv) ? g_recvWireFuncs[i]: g_wireFuncs[i];
        if (!strcmp(cwf->name, name))
		{
		    // Create the func
		    AtkWireFunc* wireFunc = (*cwf->createFunc)();
	        return(wireFunc);
        }
	}
    return(NULL);
}

AtkWireFunc*
AtkWireFunc::findRecv(const char* name)
{
    return(find(name, 1));
}

void
AtkWireFunc::addToArray(const char* name, AtkCreateFunc createFunc)
{
    struct AtkCreateWireFunc* cwf = new AtkCreateWireFunc;
    cwf->createFunc = createFunc;
#if defined(_WINDOWS)
	cwf->name = _strdup(name);
#else
    cwf->name = strdup(name);
#endif
    g_wireFuncs.add(cwf);
    //printf("Added: %s to array - len %d\n", name, wireFuncs.getLength());
}

void
AtkWireFunc::addToRecvArray(const char* name, AtkCreateFunc createFunc)
{
    struct AtkCreateWireFunc* cwf = new AtkCreateWireFunc;
    cwf->createFunc = createFunc;
#if defined(_WINDOWS)
	cwf->name = _strdup(name);
#else
    cwf->name = strdup(name);
#endif
    g_recvWireFuncs.add(cwf);
    //printf("Added: %s to recv array - len %d\n", name, recvWireFuncs.getLength());
}

AtkWireMsg* 
AtkWireFunc::sendMsg(AtkWired* wired, AtkWireMsg* msg)
{
    MLE_ASSERT(wired);
    MLE_ASSERT(msg);

    if (m_sendSynced)
	{
		return(wired->getWire()->sendSyncMsg(wired, msg));
    } else
	{
		wired->getWire()->sendMsg(msg);
    }
    return(NULL);

}

AtkWireMsg*
AtkWireFunc::recvMsg(AtkWired*, AtkWireMsg* msg)
{
    MLE_ASSERT(msg);

    // The callback takes the message.
    if (m_recvCB) (*m_recvCB)(m_recvData, msg);
    else delete msg;

    return(0);
}

void
AtkWireFunc::printWireFuncs(int recv)
{
    int len = (recv) ? g_recvWireFuncs.getLength() : g_wireFuncs.getLength();
    for (int i=0; i<len; i++)
	{
       struct AtkCreateWireFunc* cwf = (recv) ? g_recvWireFuncs[i]: g_wireFuncs[i];
       printf("WF: %s\n", cwf->name);
    }
}

void *
AtkWireFunc::operator new(size_t tSize)
{
	void *p = mlMalloc(tSize);
	return p;
}

void
AtkWireFunc::operator delete(void *p)
{
	mlFree(p);
}

void*
AtkWireFunc::operator new[](size_t tSize)
{
    void* p = mlMalloc(tSize);
    return p;
}

void
AtkWireFunc::operator delete[](void* p)
{
    mlFree(p);
}
