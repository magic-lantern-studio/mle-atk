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

// AtkWireMsg: the first tests (Phase 1). The parameters, their errors and
// the header are tested in Phase 3.

#include <string.h>

#include "gtest/gtest.h"

#include "mle/AtkWireMsg.h"

namespace {

TEST(WireMsgTest, ANewMessageHasOnlyItsHeader)
{
    AtkWireMsg msg(NULL, "Play");
    EXPECT_STREQ(msg.m_msgName, "Play");
    EXPECT_EQ(msg.getDataLength(), 0);
    EXPECT_EQ(msg.m_totalMsgLen, msg.getHeaderLength());
    EXPECT_FALSE(msg.isSyncMsg());
}

TEST(WireMsgTest, AnIntegerAndAStringAreReadBackInOrder)
{
    AtkWireMsg msg(NULL, "Init");
    msg.addParam(640);
    msg.addParam("stage");
    msg.resetParam();

    int w = 0;
    char name[16];
    EXPECT_EQ(msg.getParam(w), 0);
    EXPECT_EQ(w, 640);
    EXPECT_EQ(msg.getParam(name), 0);
    EXPECT_STREQ(name, "stage");
}

TEST(WireMsgTest, ReadingMoreThanWasAddedIsAnError)
{
    AtkWireMsg msg(NULL, "Init");
    msg.addParam(1);
    msg.resetParam();
    int i = 0;
    EXPECT_EQ(msg.getParam(i), 0);
    EXPECT_EQ(msg.getParam(i), -1);
}

TEST(WireMsgTest, ReplyIsRecognizedInAnyCase)
{
    AtkWireMsg reply(NULL, "reply");
    EXPECT_TRUE(reply.isReplyMsg());
    AtkWireMsg other(NULL, "Replyx");
    EXPECT_FALSE(other.isReplyMsg());
}

}  // namespace
