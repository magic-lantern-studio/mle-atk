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

// AtkWireMsg: the header, each type of parameter written and read back, and
// the readers against data that is short, wrong or not terminated.

#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <unistd.h>
#include <vector>

#include "gtest/gtest.h"

#include "fixtures.h"
#include "math/transfrm.h"
#include "mle/mlMalloc.h"
#include "mle/AtkWireMsg.h"
// Included again: the packing of the class must not remain.
#include "mle/AtkWireMsg.h"

// A structure that follows the header is laid out as usual.
struct AfterTheHeader { char c; void *p; };
static_assert(sizeof(AfterTheHeader) == 2 * sizeof(void *),
    "AtkWireMsg.h leaves the packing of structures changed");

namespace {

/** A message whose data is exactly these bytes, as received from a peer. */
void setData(AtkWireMsg &msg, const std::vector<char> &bytes)
{
    msg.setMsgData((void *)bytes.data(), (int)bytes.size());
    msg.resetParam();
}

/** The bytes of an int followed by more bytes. */
std::vector<char> intThen(int i, const std::vector<char> &more = {})
{
    std::vector<char> bytes((char *)&i, (char *)&i + sizeof(int));
    bytes.insert(bytes.end(), more.begin(), more.end());
    return bytes;
}

TEST(WireMsgTest, ANewMessageHasOnlyItsHeader)
{
    AtkWireMsg msg(NULL, "Play");
    EXPECT_STREQ(msg.m_msgName, "Play");
    EXPECT_EQ(msg.getDataLength(), 0);
    EXPECT_EQ(msg.m_totalMsgLen, msg.getHeaderLength());
    EXPECT_EQ(msg.getStartAddress(), (void *)&msg.m_totalMsgLen);
    EXPECT_FALSE(msg.isSyncMsg());
}

TEST(WireMsgTest, TheConstructorKeepsItsArguments)
{
    int object = 0;
    char data[4] = { 1, 2, 3, 4 };
    AtkWireMsg msg(&object, "Pick", 1, data, 4);
    EXPECT_EQ(static_cast<void *>(msg.m_destObj), &object);
    EXPECT_TRUE(msg.isSyncMsg());
    EXPECT_EQ(msg.getDataLength(), 4);
    EXPECT_NE(static_cast<void *>(msg.m_msgData), (void *)data);
    EXPECT_EQ(memcmp(msg.m_msgData, data, 4), 0);
    msg.setDestObj(NULL);
    EXPECT_EQ(static_cast<void *>(msg.m_destObj), nullptr);
}

TEST(WireMsgTest, AMessageWithNoNameHasAnEmptyName)
{
    // Made on memory that is not zero.
    void *memory = malloc(sizeof(AtkWireMsg));
    memset(memory, 'x', sizeof(AtkWireMsg));
    AtkWireMsg *msg = ::new (memory) AtkWireMsg();
    EXPECT_STREQ(msg->m_msgName, "");
    EXPECT_FALSE(msg->isReplyMsg());
    msg->~AtkWireMsg();
    free(memory);
}

TEST(WireMsgTest, ALengthWithoutDataIsNoData)
{
    AtkWireMsg msg(NULL, "Play", 0, NULL, 100);
    EXPECT_EQ(msg.getDataLength(), 0);
    AtkWireMsg negative(NULL, "Play", 0, NULL, -1);
    EXPECT_EQ(negative.getDataLength(), 0);
}

TEST(WireMsgTest, ALongNameIsCutAndTerminated)
{
    std::string name(100, 'n');
    AtkWireMsg msg(NULL, name.c_str());
    EXPECT_EQ(std::string(msg.m_msgName), std::string(MAX_MSG_NAME_LEN - 1, 'n'));
}

TEST(WireMsgTest, SetMsgNameReplacesTheName)
{
    AtkWireMsg msg(NULL, "SetViewer");
    msg.setMsgName("Play");
    EXPECT_STREQ(msg.m_msgName, "Play");
}

void setALongName()
{
    AtkWireMsg msg;
    msg.setMsgName(std::string(100, 'n').c_str());
    if (strlen(msg.m_msgName) != MAX_MSG_NAME_LEN - 1 || msg.m_destObj != NULL)
        _exit(1);
}

// A name that is too long is an assertion in Debug, and is cut in Release.
TEST(WireMsgTest, SetMsgNameDoesNotWriteBeyondTheName)
{
    ChildResult r = runInChild(setALongName);
#if defined(MLE_DEBUG)
    EXPECT_FALSE(r.exited && r.code == 0);
#else
    EXPECT_TRUE(r.exited);
    EXPECT_EQ(r.code, 0);
#endif
}

TEST(WireMsgTest, ReplyIsRecognizedInAnyCase)
{
    EXPECT_TRUE(AtkWireMsg(NULL, "reply").isReplyMsg());
    EXPECT_TRUE(AtkWireMsg(NULL, "REPLY").isReplyMsg());
    EXPECT_FALSE(AtkWireMsg(NULL, "Replyx").isReplyMsg());
}

TEST(WireMsgTest, EveryTypeIsReadBackInOrder)
{
    char block[5] = { 5, 0, 7, 0, 9 };
    float color[3] = { 0.25f, 0.5f, 1.0f };
    MlTransform in;
    memset(&in, 0, sizeof(in));
    for (unsigned int i = 0; i < sizeof(in); i++)
        ((char *)&in)[i] = (char)i;
    const char *strings[] = { "one", "two", NULL };

    AtkWireMsg msg(NULL, "All");
    msg.addParam(-640);
    msg.addParam("stage");
    msg.addParam("");
    msg.addParam((const char *)NULL);
    msg.addParam((void *)block, 5);
    msg.addParam(in);
    msg.addParam(strings);
    msg.addParam(color);
    msg.addParam(INT_MAX);

    for (int pass = 0; pass < 2; pass++)
    {
        msg.resetParam();
        int i = 0;
        char s[16];
        EXPECT_EQ(msg.getParam(i), 0);
        EXPECT_EQ(i, -640);
        EXPECT_EQ(msg.getParam(s), 0);
        EXPECT_STREQ(s, "stage");
        EXPECT_EQ(msg.getParam(s), 0);
        EXPECT_STREQ(s, "");
        EXPECT_EQ(msg.getParam(s), 0);
        EXPECT_STREQ(s, "");

        void *data = NULL;
        int len = 0;
        EXPECT_EQ(msg.getParam(data, len), 0);
        ASSERT_EQ(len, 5);
        EXPECT_EQ(memcmp(data, block, 5), 0);
        mlFree(data);

        MlTransform out;
        EXPECT_EQ(msg.getParam(out), (int)sizeof(MlTransform));
        EXPECT_EQ(memcmp(&in, &out, sizeof(in)), 0);

        char **array = NULL;
        EXPECT_EQ(msg.getParam(&array), 8);
        ASSERT_NE(array, nullptr);
        EXPECT_STREQ(array[0], "one");
        EXPECT_STREQ(array[1], "two");
        EXPECT_EQ(array[2], nullptr);
        free(array[0]);
        free(array[1]);
        mlFree(array);

        float f[3];
        EXPECT_EQ(msg.getParam(f), (int)sizeof(f));
        EXPECT_EQ(memcmp(f, color, sizeof(f)), 0);
        // What follows the string array is read from the right place.
        EXPECT_EQ(msg.getParam(i), 0);
        EXPECT_EQ(i, INT_MAX);
    }
}

TEST(WireMsgTest, ABlockIsCopiedToTheBufferOfTheCaller)
{
    char block[3] = { 1, 2, 3 }, out[3] = { 0, 0, 0 };
    AtkWireMsg msg(NULL, "Block");
    msg.addParam((void *)block, 3);
    msg.resetParam();
    EXPECT_EQ(msg.getParam((void *)out), 3);
    EXPECT_EQ(memcmp(out, block, 3), 0);
}

TEST(WireMsgTest, AnEmptyStringArray)
{
    AtkWireMsg msg(NULL, "Names");
    msg.addParam((const char **)NULL);
    msg.addParam(7);
    msg.resetParam();
    char **array = NULL;
    EXPECT_EQ(msg.getParam(&array), 0);
    ASSERT_NE(array, nullptr);
    EXPECT_EQ(array[0], nullptr);
    mlFree(array);
    int i = 0;
    EXPECT_EQ(msg.getParam(i), 0);
    EXPECT_EQ(i, 7);
}

TEST(WireMsgTest, ALongString)
{
    std::string text(100000, 's');
    AtkWireMsg msg(NULL, "Long");
    msg.addParam(text.c_str());
    std::vector<char> out(text.size() + 1);
    msg.resetParam();
    EXPECT_EQ(msg.getParam(out.data()), 0);
    EXPECT_EQ(std::string(out.data()), text);
}

// A block that has nothing in it keeps its place, so that what follows is
// read from the right place.
TEST(WireMsgTest, AnEmptyBlockKeepsItsPlace)
{
    char byte = 1;
    AtkWireMsg msg(NULL, "Empty");
    msg.addParam((void *)NULL, 4);
    msg.addParam((void *)&byte, 0);
    msg.addParam((void *)&byte, -1);
    msg.addParam(42);
    msg.resetParam();
    for (int i = 0; i < 3; i++)
    {
        void *data = &byte;
        int len = -1;
        EXPECT_EQ(msg.getParam(data, len), -1);
        EXPECT_EQ(len, 0);
        EXPECT_EQ(data, nullptr);
    }
    int after = 0;
    EXPECT_EQ(msg.getParam(after), 0);
    EXPECT_EQ(after, 42);
}

TEST(WireMsgTest, EveryReaderFailsOnAMessageWithNoData)
{
    AtkWireMsg msg(NULL, "None");
    int i = 9, len = 9;
    char s[8] = "before";
    void *data = s;
    MlTransform t;
    float f[3];
    char **array = (char **)&data;
    EXPECT_EQ(msg.getParam(i), -1);
    EXPECT_EQ(msg.getParam(s), -1);
    EXPECT_STREQ(s, "");
    EXPECT_EQ(msg.getParam(data, len), -1);
    EXPECT_EQ(data, nullptr);
    EXPECT_EQ(msg.getParam((void *)s), -1);
    EXPECT_EQ(msg.getParam(t), -1);
    EXPECT_EQ(msg.getParam(f), -1);
    EXPECT_EQ(msg.getParam(&array), -1);
    EXPECT_EQ(array, nullptr);
}

TEST(WireMsgTest, AStringWithoutItsEndIsAnError)
{
    AtkWireMsg msg(NULL, "Bad");
    setData(msg, { 'a', 'b', 'c' });
    char s[64] = "before";
    EXPECT_EQ(msg.getParam(s), -1);
    EXPECT_STREQ(s, "");
}

TEST(WireMsgTest, AStringArrayWithoutItsEndIsAnError)
{
    AtkWireMsg msg(NULL, "Bad");
    char **array = NULL;
    // The last string has no end.
    setData(msg, { 'a', 0, 'b' });
    EXPECT_EQ(msg.getParam(&array), -1);
    EXPECT_EQ(array, nullptr);
    // The array has no empty string at its end.
    setData(msg, { 'a', 0, 'b', 0 });
    EXPECT_EQ(msg.getParam(&array), -1);
    EXPECT_EQ(array, nullptr);
}

TEST(WireMsgTest, ABlockLongerThanTheDataIsAnError)
{
    const int lengths[] = { 4, 1000, INT_MAX, 0, -1, INT_MIN };
    for (int length : lengths)
    {
        AtkWireMsg msg(NULL, "Bad");
        setData(msg, intThen(length, { 1, 2, 3 }));
        void *data = &msg;
        int len = 0;
        EXPECT_EQ(msg.getParam(data, len), -1) << length;
        EXPECT_EQ(data, nullptr) << length;
        msg.resetParam();
        char out[4];
        EXPECT_EQ(msg.getParam((void *)out), -1) << length;
    }
}

TEST(WireMsgTest, ShortFixedParametersAreErrors)
{
    AtkWireMsg msg(NULL, "Bad");
    setData(msg, { 1, 2, 3 });
    int i;
    float f[3];
    MlTransform t;
    EXPECT_EQ(msg.getParam(i), -1);
    EXPECT_EQ(msg.getParam(f), -1);
    EXPECT_EQ(msg.getParam(t), -1);
}

TEST(WireMsgTest, SetMsgDataAndAllocMsgDataReplaceTheData)
{
    AtkWireMsg msg(NULL, "Data");
    msg.addParam(1);
    char two[2] = { 8, 9 };
    msg.setMsgData(two, 2);
    EXPECT_EQ(msg.getDataLength(), 2);
    msg.setMsgData(NULL, 0);
    EXPECT_EQ(msg.getDataLength(), 0);
    EXPECT_EQ(static_cast<void *>(msg.m_msgData), nullptr);
    // As the wire does for a header it has received.
    msg.m_totalMsgLen = msg.getHeaderLength() + 16;
    msg.allocMsgData();
    ASSERT_NE(static_cast<void *>(msg.m_msgData), nullptr);
    memset(msg.m_msgData, 0, 16);
    msg.m_totalMsgLen = msg.getHeaderLength();
    msg.allocMsgData();
    EXPECT_EQ(static_cast<void *>(msg.m_msgData), nullptr);
}

// The header on the wire is the length, the name, the destination and the
// wait-for-reply flag, with nothing between them.
TEST(WireMsgTest, TheHeaderCarriesTheDestinationAndTheSyncFlag)
{
    PipePair pipes;
    int object;
    AtkWireMsg msg(&object, "Pick", 1);
    char *header = (char *)msg.getStartAddress();
    EXPECT_EQ((char *)&msg.m_waitForReply + 1 - header, msg.getHeaderLength());
    ASSERT_EQ(pipes.tool->sendMsg(&msg), 0);
    AtkWireMsg *got = pipes.player->recvMsg();
    ASSERT_NE(got, nullptr);
    EXPECT_EQ(static_cast<void *>(got->m_destObj), (void *)&object);
    EXPECT_TRUE(got->isSyncMsg());
    delete got;
}

}  // namespace
