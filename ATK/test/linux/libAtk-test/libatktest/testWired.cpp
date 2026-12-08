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

// AtkWired and AtkWireFunc: the registry of wire functions, declared with
// their macros, and the delivery of messages.

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <type_traits>

#include "gtest/gtest.h"

#include "fixtures.h"
#include "mle/AtkWired.h"
#include "mle/AtkWireFunc.h"

ATK_WIREFUNC_SIMPLE_HEADER(MlePlainWireFunc)
ATK_WIREFUNC_SOURCE(MlePlainWireFunc, "Plain")
ATK_WIREFUNC_SIMPLE_HEADER(MleAskWireFunc)
ATK_WIREFUNC_SYNC_SOURCE(MleAskWireFunc, "Ask")
ATK_WIREFUNC_SIMPLE_HEADER(MleHeardWireFunc)
ATK_WIREFUNC_RECV_SOURCE(MleHeardWireFunc, "Heard")

// Prints the functions of the last object that was made.
void printWireFuncs(int recv);

namespace {

void registerOnce()
{
    static bool done = false;
    if (done)
        return;
    done = true;
    MlePlainWireFunc::initClass();
    MleAskWireFunc::initClass();
    MleHeardWireFunc::initClass();
}

struct Heard
{
    int count = 0;
    std::string name;
};

void hear(void *data, AtkWireMsg *msg)
{
    Heard *heard = (Heard *)data;
    heard->count++;
    heard->name = msg->m_msgName;
    delete msg;
}

TEST(WiredTest, ItKeepsItsNameWireAndIdentifier)
{
    PipePair pipes;
    int object = 0;
    // An AtkWired owns its wire and deletes it.
    AtkWire *wire = pipes.releasePlayer();
    AtkWired wired("Player", wire, &object);
    EXPECT_STREQ(wired.getName(), "Player");
    EXPECT_EQ(wired.getWire(), wire);
    EXPECT_EQ(wired.getObjID(), &object);
}

TEST(WiredTest, UserDataIsKeptForTheTool)
{
    PipePair pipes;
    AtkWired wired("Player", pipes.releasePlayer(), NULL);
    int a = 1, b = 2;
    wired.setUserData(&a);
    wired.setUserData2(&b);
    EXPECT_EQ(wired.getUserData(), &a);
    EXPECT_EQ(wired.getUserData2(), &b);
}

TEST(WiredTest, ARegisteredFunctionIsMadeByItsName)
{
    registerOnce();
    AtkWireFunc *plain = AtkWireFunc::find("Plain");
    ASSERT_NE(plain, nullptr);
    EXPECT_STREQ(plain->getName(), "Plain");
    AtkWireFunc *heard = AtkWireFunc::findRecv("Heard");
    ASSERT_NE(heard, nullptr);
    EXPECT_STREQ(heard->getName(), "Heard");
    // What sends and what receives are registered apart.
    EXPECT_EQ(AtkWireFunc::findInArray("Heard", 0), nullptr);
    EXPECT_EQ(AtkWireFunc::findInArray("Plain", 1), nullptr);
    delete plain;
    delete heard;
}

TEST(WiredTest, ItKeepsTheFunctionsItHasFound)
{
    registerOnce();
    AtkWired wired("Object", NULL, NULL);
    AtkWireFunc *plain = wired.find("Plain");
    ASSERT_NE(plain, nullptr);
    EXPECT_EQ(wired.find("Plain"), plain);
    AtkWireFunc *heard = wired.findRecv("Heard");
    ASSERT_NE(heard, nullptr);
    EXPECT_EQ(wired.findRecv("Heard"), heard);
    EXPECT_EQ(wired.find("NoSuchThing"), nullptr);
    EXPECT_EQ(wired.find("../Plain"), nullptr);
}

TEST(WiredTest, AMessageGoesToTheFunctionOfItsName)
{
    registerOnce();
    PipePair pipes;
    AtkWired wired("Object", pipes.releasePlayer(), NULL);
    Heard heard;
    AtkWireFunc *func = wired.findRecv("Heard");
    ASSERT_NE(func, nullptr);
    func->setRecvCallback(hear, &heard);
    void *data = NULL;
    EXPECT_EQ(func->getRecvCallback(&data), &hear);
    EXPECT_EQ(data, &heard);

    pipes.tool->sendMsg(NULL, "Heard");
    EXPECT_EQ(wired.recvAndDeliverMsg(), nullptr);
    EXPECT_EQ(heard.count, 1);
    EXPECT_EQ(heard.name, "Heard");
}

// The sanitizers check that the message and its data are freed.
TEST(WiredTest, AMessageForAFunctionWithoutACallbackIsFreed)
{
    registerOnce();
    PipePair pipes;
    AtkWired wired("Object", pipes.releasePlayer(), NULL);
    pipes.tool->sendMsg(NULL, "Heard", (void *)"data", 5);
    EXPECT_EQ(wired.recvAndDeliverMsg(), nullptr);
}

TEST(WiredTest, AMessageAddressedToAnotherObjectGoesToIt)
{
    registerOnce();
    PipePair pipes;
    AtkWired wired("Object", pipes.releasePlayer(), NULL);
    AtkWired other("Other", NULL, NULL);
    Heard heard;
    other.findRecv("Heard")->setRecvCallback(hear, &heard);
    pipes.tool->sendMsg(&other, "Heard");
    wired.recvAndDeliverMsg();
    EXPECT_EQ(heard.count, 1);
}

TEST(WiredTest, ASynchronousFunctionReturnsTheReply)
{
    registerOnce();
    PipePair pipes;
    AtkWired wired("Object", pipes.releasePlayer(), NULL);
    pipes.tool->sendMsg(NULL, "Reply");
    AtkWireFunc *ask = wired.find("Ask");
    ASSERT_NE(ask, nullptr);
    AtkWireMsg question(NULL, "Ask", 1);
    AtkWireMsg *reply = ask->sendMsg(&wired, &question);
    ASSERT_NE(reply, nullptr);
    EXPECT_TRUE(reply->isReplyMsg());
    delete reply;
}

// The names of a player and of another object take different paths.
const char *g_receiverName;
void deliverAnUnknownMessage()
{
    PipePair pipes;
    AtkWired wired(g_receiverName, pipes.releasePlayer(), NULL);
    pipes.tool->sendMsg(NULL, "NoSuchThing");
    pipes.tool->sendMsg(NULL, "../../x");
    if (wired.recvAndDeliverMsg() != NULL || wired.recvAndDeliverMsg() != NULL)
        _exit(1);
}

TEST(WiredTest, AnUnknownMessageIsReportedAndDropped)
{
    for (const char *name : { "Player", "Object" })
    {
        g_receiverName = name;
        ChildResult r = runInChild(deliverAnUnknownMessage);
        EXPECT_TRUE(r.exited) << name << " signal " << r.signal;
        EXPECT_EQ(r.code, 0) << name;
    }
}

TEST(WiredTest, ThePlayerTakesTheIdentifierOfTheTool)
{
    PipePair pipes;
    AtkWired wired("Player", pipes.releasePlayer(), NULL);
    int object;
    // A pointer, as sendID sends it.
    void *id = &object;
    pipes.tool->sendMsg(NULL, "ID", &id, sizeof(id));
    wired.recvAndDeliverMsg();
    EXPECT_EQ(wired.getObjID(), id);
    // An int.
    AtkWireMsg number(NULL, "ID");
    number.addParam(1234);
    pipes.tool->sendMsg(&number);
    wired.recvAndDeliverMsg();
    EXPECT_EQ(wired.getObjID(), (void *)(intptr_t)1234);
    // Nothing: what was there is kept.
    pipes.tool->sendMsg(NULL, "ID");
    wired.recvAndDeliverMsg();
    EXPECT_EQ(wired.getObjID(), (void *)(intptr_t)1234);
}

TEST(WiredTest, SendIDSendsItsAddressToTheIdentifier)
{
    PipePair pipes;
    int object;
    AtkWired wired("Player", pipes.releasePlayer(), &object);
    wired.sendID();
    AtkWireMsg *got = pipes.tool->recvMsg();
    ASSERT_NE(got, nullptr);
    EXPECT_STREQ(got->m_msgName, "ID");
    EXPECT_EQ(static_cast<void *>(got->m_destObj), (void *)&object);
    ASSERT_EQ(got->getDataLength(), (int)sizeof(void *));
    void *sent;
    memcpy(&sent, got->m_msgData, sizeof(sent));
    EXPECT_EQ(sent, (void *)&wired);
    delete got;
    EXPECT_EQ(wired.pendingMsgs(), 0);
}

void useNoWire()
{
    AtkWired wired("Object", NULL, NULL);
    wired.sendID();
    if (wired.pendingMsgs() != 0 || wired.getFD() != -1 || wired.recvAndDeliverMsg())
        _exit(1);
}

TEST(WiredTest, WithoutAWireThereIsNothingToSendOrReceive)
{
    ChildResult r = runInChild(useNoWire);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(r.code, 0);
}

void printAfterTheObjectIsGone()
{
    delete new AtkWired("Object", NULL, NULL);
    printWireFuncs(0);
}

TEST(WiredTest, NothingRemainsOfADeletedObject)
{
    EXPECT_TRUE(std::has_virtual_destructor<AtkWired>::value);
    EXPECT_TRUE(std::has_virtual_destructor<AtkWireFunc>::value);
    ChildResult r = runInChild(printAfterTheObjectIsGone);
    EXPECT_TRUE(r.exited) << "signal " << r.signal;
    EXPECT_EQ(r.code, 0);
}

// The modules are built into a directory of their own (see CMakeLists.txt).
void useTheModules()
{
    setenv("MLE_WIREFUNC_PATH", "/no/such/directory:" ATK_TEST_PLUGIN_DIR, 1);
}

TEST(WiredTest, AMessageLoadsTheModuleOfItsName)
{
    useTheModules();
    PipePair pipes;
    AtkWired wired("Player", pipes.releasePlayer(), NULL);
    char data[3] = { 4, 5, 6 };
    pipes.tool->sendMsg(NULL, "Echo", data, 3);
    wired.recvAndDeliverMsg();
    AtkWireMsg *reply = pipes.tool->recvMsg();
    ASSERT_NE(reply, nullptr);
    EXPECT_TRUE(reply->isReplyMsg());
    ASSERT_EQ(reply->getDataLength(), 3);
    EXPECT_EQ(memcmp(reply->m_msgData, data, 3), 0);
    delete reply;
}

TEST(WiredTest, AModuleIsRegisteredOnce)
{
    useTheModules();
    // The module only receives, so looking for it to send finds nothing.
    EXPECT_EQ(AtkWireFunc::find("Echo"), nullptr);
    EXPECT_EQ(AtkWireFunc::find("Echo"), nullptr);
    delete AtkWireFunc::findRecv("Echo");
    testing::internal::CaptureStdout();
    AtkWireFunc::printWireFuncs(1);
    std::string printed = testing::internal::GetCapturedStdout();
    size_t first = printed.find("WF: Echo");
    ASSERT_NE(first, std::string::npos);
    EXPECT_EQ(printed.find("WF: Echo", first + 1), std::string::npos);
}

TEST(WiredTest, AModuleWithoutTheEntryPointIsNotUsed)
{
    useTheModules();
    testing::internal::CaptureStdout();
    EXPECT_EQ(AtkWireFunc::findRecv("Broken"), nullptr);
    EXPECT_NE(testing::internal::GetCapturedStdout().find("no initClass"),
              std::string::npos);
}

}  // namespace
