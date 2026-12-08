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

// AtkWire over a pair of pipes: messages whole and in pieces, the queue and
// the synchronous messages, the errors, and a peer that closes.

#include <fcntl.h>
#include <signal.h>
#include <string.h>
#include <sys/resource.h>
#include <unistd.h>
#include <string>
#include <thread>
#include <vector>

#include "gtest/gtest.h"

#include "fixtures.h"
#include "mle/mlErrno.h"
#include "mle/AtkWired.h"

namespace {

/** The bytes of a message as they are on the wire. */
std::vector<char> wireBytes(AtkWireMsg &msg)
{
    const char *header = (const char *)msg.getStartAddress();
    std::vector<char> bytes(header, header + msg.getHeaderLength());
    const char *data = (const char *)msg.m_msgData;
    if (msg.getDataLength() > 0)
        bytes.insert(bytes.end(), data, data + msg.getDataLength());
    return bytes;
}

void writeBytes(int fd, const char *bytes, size_t length)
{
    ASSERT_EQ(write(fd, bytes, length), (ssize_t)length);
}

/** An object that records the messages delivered to it. */
class Recorder : public AtkWired
{
  public:
    Recorder() : AtkWired("Recorder", NULL, NULL) {}
    AtkWireMsg *deliverMsg(AtkWireMsg *msg) override
    {
        names.push_back(msg->m_msgName);
        delete msg;
        return 0;
    }
    std::vector<std::string> names;
};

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
    EXPECT_EQ(static_cast<void *>(got->m_destObj), (void *)0x1234);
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

TEST(WireTest, DataOfAnySizeArrivesWhole)
{
    PipePair pipes;
    const int sizes[] = { 0, 1, 65536, 1000000 };
    for (int size : sizes)
    {
        std::vector<char> data(size);
        for (int i = 0; i < size; i++)
            data[i] = (char)(i * 7);
        int sent = -100;
        std::thread writer([&] {
            sent = pipes.tool->sendMsg(NULL, "Data", data.data(), size);
        });
        AtkWireMsg *got = pipes.player->recvMsg();
        writer.join();
        EXPECT_EQ(sent, 0);
        ASSERT_NE(got, nullptr);
        ASSERT_EQ(got->getDataLength(), size);
        EXPECT_TRUE(size == 0 || memcmp(got->m_msgData, data.data(), size) == 0);
        delete got;
    }
}

TEST(WireTest, AMessageWrittenInPiecesIsOneMessage)
{
    PipePair pipes(true);
    AtkWireMsg msg(NULL, "Pieces");
    msg.addParam("the data of the message");
    std::vector<char> bytes = wireBytes(msg);
    std::thread writer([&] {
        for (size_t at = 0; at < bytes.size(); at += 10)
        {
            writeBytes(pipes.toolWriteFd, &bytes[at],
                       std::min<size_t>(10, bytes.size() - at));
            usleep(2000);
        }
    });
    AtkWireMsg *got = pipes.player->recvMsg();
    writer.join();
    ASSERT_NE(got, nullptr);
    EXPECT_STREQ(got->m_msgName, "Pieces");
    char text[64];
    EXPECT_EQ(got->getParam(text), 0);
    EXPECT_STREQ(text, "the data of the message");
    delete got;
}

TEST(WireTest, MessagesThatArriveBeforeTheReplyAreQueued)
{
    PipePair pipes;
    Recorder caller, other;
    // What the tool sends is waiting before the question is asked.
    pipes.tool->sendMsg(NULL, "One");
    AtkWireMsg toCaller(NULL, "AskCaller", 1);
    pipes.tool->sendMsg(&toCaller);
    AtkWireMsg toOther(&other, "AskOther", 1);
    pipes.tool->sendMsg(&toOther);
    pipes.tool->sendMsg(NULL, "Two");
    pipes.tool->sendMsg(NULL, "Reply");

    AtkWireMsg *reply = pipes.player->sendSyncMsg(&caller, NULL, "Question");
    ASSERT_NE(reply, nullptr);
    EXPECT_TRUE(reply->isReplyMsg());
    delete reply;
    EXPECT_EQ(caller.names, std::vector<std::string>{ "AskCaller" });
    EXPECT_EQ(other.names, std::vector<std::string>{ "AskOther" });

    AtkWireMsg *asked = pipes.tool->recvMsg();
    ASSERT_NE(asked, nullptr);
    EXPECT_STREQ(asked->m_msgName, "Question");
    EXPECT_TRUE(asked->isSyncMsg());
    delete asked;

    ASSERT_EQ(pipes.player->getNumMsgs(), 2);
    for (const char *name : { "One", "Two" })
    {
        AtkWireMsg *got = pipes.player->recvMsg();
        ASSERT_NE(got, nullptr);
        EXPECT_STREQ(got->m_msgName, name);
        delete got;
    }
    EXPECT_EQ(pipes.player->getNumMsgs(), 0);
}

TEST(WireTest, ThePeerClosingBeforeTheReplyIsALostConnection)
{
    PipePair pipes(true);
    Recorder caller;
    pipes.closeToolWrite();
    EXPECT_EQ(pipes.player->sendSyncMsg(&caller, NULL, "Question"), nullptr);
    EXPECT_TRUE(pipes.player->getLostConnection());
    EXPECT_EQ(pipes.player->sendSyncMsg(&caller, NULL, "Question"), nullptr);
}

TEST(WireTest, SendingReportsWhatIsWrong)
{
    PipePair pipes;
    EXPECT_EQ(pipes.player->sendMsg((AtkWireMsg *)NULL), -1);
    AtkWire noWriter(-1, -1);
    EXPECT_EQ(noWriter.sendMsg(NULL, "Play"), -2);
    EXPECT_EQ(noWriter.recvMsg(), nullptr);
    AtkWire closed(1000, 1001);
    EXPECT_EQ(closed.sendMsg(NULL, "Play"), -3);
    EXPECT_EQ(closed.recvMsg(), nullptr);
}

// What the process does with SIGPIPE is its own: the default, or a handler.
volatile sig_atomic_t g_signals;
void countSignal(int) { g_signals++; }
void (*g_disposition)(int);

void sendToAClosedReader()
{
    signal(SIGPIPE, g_disposition);
    int in[2], out[2];
    if (pipe(in) || pipe(out))
        _exit(1);
    close(out[0]);
    AtkWire wire(in[0], out[1]);
    if (wire.sendMsg(NULL, "Play") >= 0)
        _exit(2);
    // The disposition and the signal mask are as they were, nothing is
    // pending, and the handler was not called for the write of the wire.
    struct sigaction action;
    sigset_t mask, pending;
    sigaction(SIGPIPE, NULL, &action);
    sigprocmask(SIG_BLOCK, NULL, &mask);
    sigpending(&pending);
    if (action.sa_handler != g_disposition)
        _exit(3);
    if (sigismember(&mask, SIGPIPE) || sigismember(&pending, SIGPIPE))
        _exit(4);
    if (g_signals != 0)
        _exit(5);
}

TEST(WireTest, SendingToAClosedReaderIsAnErrorAndNotASignal)
{
    for (auto disposition : { SIG_DFL, countSignal })
    {
        g_disposition = disposition;
        ChildResult r = runInChild(sendToAClosedReader);
        EXPECT_TRUE(r.exited) << "signal " << r.signal;
        EXPECT_EQ(r.code, 0);
    }
}

// The tool writes the first bytes of a message and closes. The exit code of
// the child says what went wrong.
void receiveACutMessage(size_t length)
{
    PipePair pipes(true);
    AtkWireMsg msg(NULL, "Cut");
    msg.addParam("some data that does not all arrive");
    std::vector<char> bytes = wireBytes(msg);
    if (write(pipes.toolWriteFd, bytes.data(), length) != (ssize_t)length)
        _exit(1);
    pipes.closeToolWrite();
    mlSetErrno(0);
    if (pipes.player->recvMsg() != NULL)
        _exit(2);
    if (!pipes.player->getLostConnection())
        _exit(3);
    if (mlGetErrno() != MLE_E_ATKLIB_CONNECTION_LOST)
        _exit(4);
}
void cutInTheHeader() { receiveACutMessage(20); }
void cutAfterTheHeader() { receiveACutMessage(45); }
void cutInTheData() { receiveACutMessage(55); }

TEST(WireTest, ThePeerClosingInTheMiddleOfAMessageIsALostConnection)
{
    for (auto cut : { cutInTheHeader, cutAfterTheHeader, cutInTheData })
    {
        ChildResult r = runInChild(cut);
        EXPECT_TRUE(r.exited) << "signal " << r.signal;
        EXPECT_EQ(r.code, 0);
    }
}

// A header whose total length cannot be: what follows cannot be understood.
int g_badLength;
void receiveABadLength()
{
    // Memory is limited so that a very large length cannot be allocated.
#if !defined(__SANITIZE_ADDRESS__)
    struct rlimit limit = { 1UL << 30, 1UL << 30 };
    setrlimit(RLIMIT_AS, &limit);
#endif
    PipePair pipes(true);
    AtkWireMsg msg(NULL, "Bad");
    msg.m_totalMsgLen = g_badLength;
    if (write(pipes.toolWriteFd, msg.getStartAddress(), msg.getHeaderLength()) !=
        msg.getHeaderLength())
        _exit(1);
    pipes.closeToolWrite();
    if (pipes.player->recvMsg() != NULL)
        _exit(2);
    if (!pipes.player->getLostConnection())
        _exit(3);
}

TEST(WireTest, AHeaderWithAnImpossibleLengthIsALostConnection)
{
    for (int length : { -1, 0, 44, 0x7fffffff })
    {
        g_badLength = length;
        ChildResult r = runInChild(receiveABadLength);
        EXPECT_TRUE(r.exited) << length << " signal " << r.signal;
        EXPECT_EQ(r.code, 0) << length;
    }
}

TEST(WireTest, AReceivedNameIsTerminated)
{
    PipePair pipes(true);
    AtkWireMsg msg(NULL, "");
    memset(msg.m_msgName, 'n', MAX_MSG_NAME_LEN);
    writeBytes(pipes.toolWriteFd, (char *)msg.getStartAddress(), msg.getHeaderLength());
    AtkWireMsg *got = pipes.player->recvMsg();
    ASSERT_NE(got, nullptr);
    EXPECT_EQ(std::string(got->m_msgName), std::string(MAX_MSG_NAME_LEN - 1, 'n'));
    delete got;
}

TEST(WireTest, DeletingTheWireClosesItsDescriptorsAndFreesTheQueue)
{
    int in[2], out[2];
    ASSERT_EQ(pipe(in), 0);
    ASSERT_EQ(pipe(out), 0);
    AtkWire tool(out[0], in[1]);
    AtkWire *player = new AtkWire(in[0], out[1]);
    Recorder caller;
    tool.sendMsg(NULL, "Queued");
    tool.sendMsg(NULL, "Reply");
    delete player->sendSyncMsg(&caller, NULL, "Question");
    EXPECT_EQ(player->getNumMsgs(), 1);
    delete player;
    EXPECT_EQ(fcntl(in[0], F_GETFD), -1);
    EXPECT_EQ(fcntl(out[1], F_GETFD), -1);
}

}  // namespace
