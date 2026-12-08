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

// The fuzz target of the ATK: what a player reads from the other process. The
// first byte of an input says what the rest is given to:
//   'D'  the parameter decoders of AtkWireMsg: a count, that many bytes that
//        choose the decoders to call, and the data of the message
//   'W'  AtkWire::recvMsg: the bytes that arrive on the pipe
//   'P'  MlePlayer::deliverMsg: the name of a message, a 0, and its data
// deliverMsg is given to a player that only records its handlers, so that no
// stage is needed.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <algorithm>
#include <vector>

#include "mle/mlMalloc.h"
#include "mle/AtkWire.h"

#include "messages.h"

// A header may claim more data than there is memory for; the wire must report
// that, and not the sanitizer.
extern "C" const char *__asan_default_options()
{
    return "allocator_may_return_null=1";
}

// For LeakSanitizer: the registry of wire functions lives as long as the
// process.
extern "C" const char *__lsan_default_suppressions()
{
    return "leak:AtkWireFunc::addToArray\nleak:AtkWireFunc::addToRecvArray\n";
}

static void fuzzDecoders(const uint8_t *data, size_t size)
{
    if (size < 1)
        return;
    size_t ops = std::min<size_t>(data[0], size - 1);
    const uint8_t *op = data + 1;
    int length = (int)(size - 1 - ops);
    AtkWireMsg msg(NULL, "Fuzz", 0, (void *)(op + ops), length);

    // getParam(char*) and getParam(void*) take a buffer of the caller.
    std::vector<char> buffer(length + 1);
    for (size_t i = 0; i < ops; i++)
    {
        switch (op[i] % 9)
        {
          case 0: { int n; msg.getParam(n); break; }
          case 1: msg.getString(buffer.data(), op[i] / 9); break;
          case 2: msg.getParam(buffer.data()); break;
          case 3:
          {
              void *block = NULL;
              int n = 0;
              if (msg.getParam(block, n) == 0)
                  mlFree(block);
              break;
          }
          case 4: msg.getParam((void *)buffer.data()); break;
          case 5: { MlTransform t; msg.getParam(t); break; }
          case 6:
          {
              char **strings = NULL;
              if (msg.getParam(&strings) >= 0)
              {
                  for (int j = 0; strings[j]; j++)
                      free(strings[j]);
                  mlFree(strings);
              }
              break;
          }
          case 7: { float f[3]; msg.getParam(f); break; }
          case 8: msg.resetParam(); break;
        }
    }
}

static void fuzzWire(const uint8_t *data, size_t size)
{
    int in[2], out[2];
    if (pipe(in) || pipe(out))
        abort();
    // No more than a pipe holds, because nothing reads while it is written.
    size = std::min<size_t>(size, 60000);
    if (write(in[1], data, size) != (ssize_t)size)
        abort();
    close(in[1]);
    {
        AtkWire wire(in[0], out[1]);
        while (AtkWireMsg *msg = wire.recvMsg())
            delete msg;
    }
    close(out[0]);
}

static void fuzzPlayer(const uint8_t *data, size_t size)
{
    char name[MAX_MSG_NAME_LEN] = "";
    size_t i = 0;
    while (i < size && data[i])
    {
        if (i < sizeof(name) - 1)
            name[i] = (char)data[i];
        i++;
    }
    if (i < size)
        i++;

    // A player without a wire: the handlers only record.
    static Recorder *player = new Recorder(NULL);
    AtkWireMsg *msg =
        new AtkWireMsg(NULL, name, 0, (void *)(data + i), (int)(size - i));
    player->deliverMsg(msg);
    g_called.clear();
}

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
    // The ATK prints what it refuses.
    if (!freopen("/dev/null", "w", stdout))
        abort();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size == 0)
        return 0;
    switch (data[0])
    {
      case 'D': fuzzDecoders(data + 1, size - 1); break;
      case 'W': fuzzWire(data + 1, size - 1); break;
      case 'P': fuzzPlayer(data + 1, size - 1); break;
    }
    return 0;
}
