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

// A wire function module for the tests: it answers the message "Echo" with a
// "Reply" that holds the same data.

#include <stdio.h>

#include "mle/AtkWired.h"
#include "mle/AtkWire.h"
#include "mle/AtkWireMsg.h"
#include "mle/AtkWireFunc.h"

ATK_WIREFUNC_SIMPLE_RECV_HEADER(MleEchoWireFunc)
ATK_WIREFUNC_RECV_SOURCE(MleEchoWireFunc, "Echo")
ATK_WIREFUNC_MODULE(MleEchoWireFunc)

AtkWireMsg *MleEchoWireFunc::recvMsg(AtkWired *wired, AtkWireMsg *msg)
{
    wired->getWire()->sendMsg(NULL, "Reply", msg->m_msgData, msg->getDataLength());
    delete msg;
    return 0;
}
