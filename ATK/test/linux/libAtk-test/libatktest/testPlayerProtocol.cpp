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

// The player protocol, decoding: every message that MlePlayer takes, with good,
// short, unterminated and oversized parameters. The handlers are replaced by
// ones that record how they were called, so no stage is needed. What the
// handlers do is tested separately.

#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

#include "gtest/gtest.h"

#include "fixtures.h"
#include "messages.h"
#include "math/transfrm.h"
#include "mle/MlePlayer.h"
#include "mle/AtkWireMsg.h"

namespace {

struct Player
{
    Player() : player(new Recorder(pipes.releasePlayer())) { g_called.clear(); }
    ~Player() { delete player; }
    PipePair pipes;
    Recorder *player;
};

TEST(PlayerProtocolTest, EveryMessageReachesItsHandler)
{
    Player p;
    for (const Message &m : kMessages)
    {
        g_called.clear();
        EXPECT_EQ(p.player->deliverMsg(build(m, strlen(m.params))), nullptr);
        EXPECT_EQ(g_called, m.expected) << m.name;
    }
}

TEST(PlayerProtocolTest, AMessageWithTooFewParametersIsDropped)
{
    Player p;
    for (const Message &m : kMessages)
        for (size_t count = 0; count < strlen(m.params); count++)
        {
            g_called.clear();
            p.player->deliverMsg(build(m, count));
            EXPECT_EQ(g_called, "") << m.name << " with " << count;
        }
}

TEST(PlayerProtocolTest, ANameThatIsTooLongIsDropped)
{
    Player p;
    for (const Message &m : kMessages)
        for (size_t i = 0; i < strlen(m.params); i++)
        {
            if (m.params[i] != 's')
                continue;
            g_called.clear();
            p.player->deliverMsg(build(m, strlen(m.params), (int)i));
            EXPECT_EQ(g_called, "") << m.name << " parameter " << i;
        }
}

TEST(PlayerProtocolTest, DataThatIsNotATerminatedStringIsDropped)
{
    Player p;
    for (const Message &m : kMessages)
    {
        if (strcmp(m.params, "r"))
            continue;
        g_called.clear();
        AtkWireMsg *msg = new AtkWireMsg(NULL, m.name);
        msg->setMsgData((void *)"abc", 3);
        p.player->deliverMsg(msg);
        EXPECT_EQ(g_called, "") << m.name;
    }
}

TEST(PlayerProtocolTest, AnUnknownMessageIsDropped)
{
    Player p;
    EXPECT_EQ(p.player->deliverMsg(new AtkWireMsg(NULL, "NoSuchThing")), nullptr);
    EXPECT_EQ(g_called, "");
}

}  // namespace
