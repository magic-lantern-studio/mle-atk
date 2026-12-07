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

// AtkWire over a pair of pipes: the first tests (Phase 1). The partial
// messages, the queue, the synchronous messages and the errors are tested in
// Phase 4.

#include <string.h>
#include <unistd.h>

#include "gtest/gtest.h"

#include "fixtures.h"

namespace {

TEST(WireTest, AMessageGoesFromTheToolToThePlayer)
{
    PipePair pipes;
    AtkWireMsg msg((void *)0x1234, "SetCamera");
    msg.addParam("set1");
    msg.addParam(3);
    ASSERT_EQ(pipes.tool->sendMsg(&msg), 0);

    AtkWireMsg *got = pipes.player->recvMsg();
    ASSERT_NE(got, nullptr);
    EXPECT_STREQ(got->m_msgName, "SetCamera");
    EXPECT_EQ(got->m_destObj, (void *)0x1234);
    EXPECT_EQ(got->getDataLength(), msg.getDataLength());
    char set[16];
    int camera = 0;
    EXPECT_EQ(got->getParam(set), 0);
    EXPECT_STREQ(set, "set1");
    EXPECT_EQ(got->getParam(camera), 0);
    EXPECT_EQ(camera, 3);
    delete got;
}

TEST(WireTest, MessagesArriveInTheOrderTheyWereSent)
{
    PipePair pipes;
    pipes.tool->sendMsg(NULL, "One");
    pipes.tool->sendMsg(NULL, "Two");
    pipes.tool->sendMsg(NULL, "Three");

    const char *names[] = { "One", "Two", "Three" };
    for (int i = 0; i < 3; i++)
    {
        AtkWireMsg *got = pipes.player->recvMsg();
        ASSERT_NE(got, nullptr);
        EXPECT_STREQ(got->m_msgName, names[i]);
        delete got;
    }
}

TEST(WireTest, AMessageGoesBackFromThePlayerToTheTool)
{
    PipePair pipes;
    char data[3] = { 1, 2, 3 };
    ASSERT_EQ(pipes.player->sendMsg(NULL, "Reply", data, 3), 0);
    AtkWireMsg *got = pipes.tool->recvMsg();
    ASSERT_NE(got, nullptr);
    EXPECT_TRUE(got->isReplyMsg());
    EXPECT_EQ(got->getDataLength(), 3);
    EXPECT_EQ(memcmp(got->m_msgData, data, 3), 0);
    delete got;
}

TEST(WireTest, ThePeerClosingBetweenMessagesIsALostConnection)
{
    PipePair pipes(true);
    pipes.closeToolWrite();
    EXPECT_EQ(pipes.player->recvMsg(), nullptr);
    EXPECT_TRUE(pipes.player->getLostConnection());
    // Once the connection is lost nothing more is sent.
    EXPECT_EQ(pipes.player->sendMsg(NULL, "Play"), -1);
}

TEST(WireTest, ARawWriteOfAMessageIsReceived)
{
    PipePair pipes(true);
    AtkWireMsg msg(NULL, "Pause");
    ASSERT_EQ(write(pipes.toolWriteFd, msg.getStartAddress(), msg.getHeaderLength()),
              msg.getHeaderLength());
    AtkWireMsg *got = pipes.player->recvMsg();
    ASSERT_NE(got, nullptr);
    EXPECT_STREQ(got->m_msgName, "Pause");
    delete got;
}

}  // namespace
