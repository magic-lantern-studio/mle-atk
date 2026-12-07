// COPYRIGHT_BEGIN
//
// The MIT License (MIT)
//
// Copyright (c) 2026 Wizzer Works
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
//  For information concerning this header file, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END

// Include system header files.
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#include "fixtures.h"

PipePair::PipePair(bool rawTool)
  : player(NULL), tool(NULL), toolWriteFd(-1), toolReadFd(-1)
{
    int toPlayer[2], toTool[2];
    if (pipe(toPlayer) != 0 || pipe(toTool) != 0)
    {
        perror("pipe");
        abort();
    }
    // A write to a pipe whose reader is closed must be an error, not a signal.
    signal(SIGPIPE, SIG_IGN);

    player = new AtkWire(toPlayer[0], toTool[1]);
    if (rawTool)
    {
        toolWriteFd = toPlayer[1];
        toolReadFd = toTool[0];
    }
    else
        tool = new AtkWire(toTool[0], toPlayer[1]);
}

PipePair::~PipePair()
{
    delete player;
    delete tool;
    if (toolWriteFd >= 0)
        close(toolWriteFd);
    if (toolReadFd >= 0)
        close(toolReadFd);
}

AtkWire *PipePair::releasePlayer()
{
    AtkWire *wire = player;
    player = NULL;
    return wire;
}

void PipePair::closeToolWrite()
{
    if (toolWriteFd >= 0)
    {
        close(toolWriteFd);
        toolWriteFd = -1;
    }
}

ChildResult runInChild(void (*fn)(void), unsigned int seconds)
{
    ChildResult result = { false, -1, 0 };
    fflush(stdout);
    fflush(stderr);
    pid_t pid = fork();
    if (pid < 0)
        return result;
    if (pid == 0)
    {
        // A crash must end at once and not leave a core file.
        struct rlimit noCore = { 0, 0 };
        setrlimit(RLIMIT_CORE, &noCore);
        alarm(seconds);
        // An exception must not go back to the test in the child.
        try
        {
            fn();
        }
        catch (...)
        {
            fflush(stdout);
            _exit(kChildThrew);
        }
        fflush(stdout);
        _exit(0);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status))
    {
        result.exited = true;
        result.code = WEXITSTATUS(status);
    }
    else if (WIFSIGNALED(status))
        result.signal = WTERMSIG(status);
    return result;
}
