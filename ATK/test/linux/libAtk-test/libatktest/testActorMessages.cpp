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

// What the actor messages of the player do: properties and transforms read,
// written and watched, through the getters and setters of a test actor.

#include <string.h>
#include <string>
#include <vector>

#include "gtest/gtest.h"

#include "fixtures.h"
#include "math/scalar.h"
#include "math/vector.h"
#include "math/transfrm.h"
#include "mle/mlArray.h"
#include "mle/mlMalloc.h"
#include "mle/Dwp.h"
#include "mle/MleActor.h"
#include "mle/MleActorClass.h"
#include "mle/AtkWireMsg.h"
#include "mle/MlePlayer.h"

// An actor with a property of each kind, written as the parts write theirs: a
// getter copies the value into what it is given.
class PropertyActor : public MleActor
{
    MLE_ACTOR_HEADER(PropertyActor);

  public:
    PropertyActor() : count(7), speed(1.5f), label(NULL)
    {
        position[0] = 1; position[1] = 2; position[2] = 3;
        label = strdup("first");
        ages.resize(2);
        ages[0] = 4; ages[1] = 5;
    }
    ~PropertyActor() { free(label); }

    static void getProperty(MleObject *object, const char *name, unsigned char **value)
    {
        PropertyActor *a = (PropertyActor *)object;
        if (!strcmp(name, "count")) *(int *)value = a->count;
        else if (!strcmp(name, "speed")) *(MlScalar *)value = a->speed;
        else if (!strcmp(name, "position")) *(MlVector3 *)value = a->position;
        else if (!strcmp(name, "label")) *value = (unsigned char *)a->label;
        else if (!strcmp(name, "ages")) *(MleArray<int> *)value = a->ages;
    }

    static void setProperty(MleObject *object, const char *name, unsigned char *value)
    {
        PropertyActor *a = (PropertyActor *)object;
        if (!strcmp(name, "count")) a->count = *(int *)value;
        else if (!strcmp(name, "speed")) a->speed = *(MlScalar *)value;
        else if (!strcmp(name, "position")) a->position = *(MlVector3 *)value;
        else if (!strcmp(name, "label")) { free(a->label); a->label = strdup((char *)value); }
        else if (!strcmp(name, "ages"))
        {
            MleArray<int> &from = *(MleArray<int> *)value;
            a->ages.resize(from.size());
            for (int i = 0; i < from.size(); i++)
                a->ages[i] = from[i];
        }
    }

    int count;
    MlScalar speed;
    MlVector3 position;
    char *label;
    MleArray<int> ages;
};

MLE_ACTOR_SOURCE(PropertyActor, MleActor)

void PropertyActor::initClass()
{
    mleRegisterActorClass(PropertyActor, MleActor);
    mleRegisterActorMember(PropertyActor, count, int);
    mleRegisterActorMember(PropertyActor, speed, MlScalar);
    mleRegisterActorMember(PropertyActor, position, MlVector3);
    mleRegisterActorMember(PropertyActor, label, string);
    mleRegisterActorMember(PropertyActor, ages, IntArray);
}

namespace {

// A value on the wire is a workprint: it starts with this line.
const std::string kHeader = "#DWP 1.0 ascii\n";

class ActorMessageTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        static bool initialized = false;
        if (!initialized)
        {
            mleDwpInit();
            PropertyActor::initClass();
            initialized = true;
        }
        player = new MlePlayer(pipes.releasePlayer(), NULL);
        actor = new PropertyActor;
        actor->setName("hero");
    }
    void TearDown() override
    {
        delete player;
        delete actor;
    }

    void deliver(AtkWireMsg *msg)
    {
        msg->resetParam();
        player->deliverMsg(msg);
    }
    // A message with these strings.
    AtkWireMsg *message(const char *name, std::vector<const char *> strings)
    {
        AtkWireMsg *msg = new AtkWireMsg(NULL, name);
        for (const char *s : strings)
            msg->addParam(s);
        return msg;
    }
    void set(const char *property, const std::string &value)
    {
        std::string text = kHeader + value;
        send(property, text.c_str(), (int)text.size() + 1);
    }
    void send(const char *property, const char *data, int length)
    {
        AtkWireMsg *msg =
            message("SetActorProperty", { "PropertyActor", "hero", property });
        msg->addParam((void *)data, length);
        deliver(msg);
    }
    // The reply of GetActorProperty: the value as in a workprint.
    std::string get(const char *property)
    {
        deliver(message("GetActorProperty", { "PropertyActor", "hero", property }));
        AtkWireMsg *reply = pipes.tool->recvMsg();
        if (!reply)
            return "no reply";
        std::string text(reply->m_msgData ? (char *)reply->m_msgData : "");
        delete reply;
        return text;
    }

    PipePair pipes;
    MlePlayer *player;
    PropertyActor *actor;
};

// The numbers of a workprint value, however it is laid out.
std::vector<float> numbers(const std::string &text)
{
    std::vector<float> found;
    EXPECT_EQ(text.compare(0, 14, kHeader, 0, 14), 0) << text;
    size_t line = text.find('\n');
    const char *p = text.c_str() + (line == std::string::npos ? text.size() : line);
    while (*p)
    {
        char *end;
        float f = strtof(p, &end);
        if (end == p)
            p++;
        else
        {
            found.push_back(f);
            p = end;
        }
    }
    return found;
}

TEST_F(ActorMessageTest, APropertyOfEachKindIsRead)
{
    EXPECT_EQ(numbers(get("count")), std::vector<float>({ 7 }));
    EXPECT_EQ(numbers(get("speed")), std::vector<float>({ 1.5f }));
    EXPECT_EQ(numbers(get("position")), std::vector<float>({ 1, 2, 3 }));
    EXPECT_NE(get("label").find("first"), std::string::npos);
    std::vector<float> ages = numbers(get("ages"));
    ASSERT_GE(ages.size(), 2u);
    EXPECT_EQ(ages[ages.size() - 2], 4);
    EXPECT_EQ(ages.back(), 5);
}

TEST_F(ActorMessageTest, APropertyIsWritten)
{
    set("count", "42");
    EXPECT_EQ(actor->count, 42);
    set("speed", "2.5");
    EXPECT_EQ(actor->speed, 2.5f);
    set("position", "4 5 6");
    EXPECT_EQ(actor->position[0], 4.0f);
    EXPECT_EQ(actor->position[2], 6.0f);
    std::string first = get("label");
    set("label", "other");
    EXPECT_STREQ(actor->label, "other");
    send("label", first.c_str(), (int)first.size() + 1);
    EXPECT_STREQ(actor->label, "first");
}

TEST_F(ActorMessageTest, ABadValueChangesNothing)
{
    std::string unterminated = kHeader + "99";
    send("count", unterminated.c_str(), (int)unterminated.size());
    send("count", "99", 3);         // no header
    set("count", "word");           // not a number
    set("position", "4 5");         // too few numbers
    EXPECT_EQ(actor->count, 7);
    EXPECT_EQ(actor->position[0], 1.0f);
}

TEST_F(ActorMessageTest, TheTransformIsReadAndWritten)
{
    MlTransform t;
    t.makeIdentity();
    t[3][0] = 10; t[3][1] = 20; t[3][2] = 30;
    AtkWireMsg *msg = message("SetTransform", { "hero" });
    msg->addParam(t);
    deliver(msg);
    EXPECT_EQ(actor->position[1], 20.0f);

    deliver(message("GetTransform", { "hero" }));
    AtkWireMsg *reply = pipes.tool->recvMsg();
    ASSERT_NE(reply, nullptr);
    MlTransform got;
    ASSERT_GT(reply->getParam(got), 0);
    EXPECT_EQ(got[3][0], 10.0f);
    EXPECT_EQ(got[3][2], 30.0f);
    delete reply;
}

TEST_F(ActorMessageTest, AChangeOfARegisteredPropertyIsSentOnce)
{
    deliver(message("RegisterProp", { "hero", "count" }));
    deliver(message("RegisterProp", { "hero", "label" }));
    deliver(message("RegisterProp", { "hero", "nothing" }));
    player->notifyPropChanged();

    actor->count = 8;
    free(actor->label);
    actor->label = strdup("a longer label than before");
    player->notifyPropChanged();
    player->notifyPropChanged();

    AtkWireMsg *change = pipes.tool->recvMsg();
    ASSERT_NE(change, nullptr);
    EXPECT_STREQ(change->m_msgName, "PropertyChange");
    char name[32], property[32];
    ASSERT_EQ(change->getString(name, 32), 0);
    ASSERT_EQ(change->getString(property, 32), 0);
    EXPECT_STREQ(property, "count");
    void *data = NULL;
    int length = 0;
    ASSERT_EQ(change->getParam(data, length), 0);
    ASSERT_EQ(length, (int)sizeof(int));
    EXPECT_EQ(*(int *)data, 8);
    mlFree(data);
    delete change;

    change = pipes.tool->recvMsg();
    ASSERT_NE(change, nullptr);
    ASSERT_EQ(change->getString(name, 32), 0);
    ASSERT_EQ(change->getString(property, 32), 0);
    EXPECT_STREQ(property, "label");
    ASSERT_EQ(change->getParam(data, length), 0);
    EXPECT_STREQ((char *)data, "a longer label than before");
    mlFree(data);
    delete change;

    // Once unregistered, a change is not sent.
    deliver(message("UnregisterProp", { "hero", "count" }));
    deliver(message("UnregisterProp", { "hero", "label" }));
    actor->count = 9;
    player->notifyPropChanged();
    player->sendStats(0);
    change = pipes.tool->recvMsg();
    ASSERT_NE(change, nullptr);
    EXPECT_STRNE(change->m_msgName, "PropertyChange");
    delete change;
}

TEST_F(ActorMessageTest, TheNamesOfADatasetThatIsNotThereAreNone)
{
    deliver(message("GetActorPropertyNames", { "hero", "nothing" }));
    AtkWireMsg *reply = pipes.tool->recvMsg();
    ASSERT_NE(reply, nullptr);
    EXPECT_EQ(reply->getDataLength(), 1);
    delete reply;
}

TEST_F(ActorMessageTest, AReplyOfTheToolThatIsNoWorkprintGivesNothing)
{
    // The replies are on the wire before the player asks.
    const char text[] = "no workprint";
    for (int i = 0; i < 4; i++)
    {
        pipes.tool->sendMsg(NULL, "Reply");
        pipes.tool->sendMsg(NULL, "Reply", (void *)text, 4);
        pipes.tool->sendMsg(NULL, "Reply", (void *)text, sizeof(text));
    }
    for (int i = 0; i < 3; i++)
        EXPECT_EQ(player->sendGetWorkprintGroup("g"), nullptr);
    for (int i = 0; i < 3; i++)
        EXPECT_EQ(player->sendGetWorkprintScene("s"), nullptr);
    for (int i = 0; i < 3; i++)
        EXPECT_EQ(player->sendGetWorkprintMediaRef("m"), nullptr);
    for (int i = 0; i < 3; i++)
        EXPECT_EQ(player->sendGetWorkprintSet("t"), nullptr);
}

// The sanitizers check that each is freed once.
TEST_F(ActorMessageTest, APlayerWithRegisteredPropertiesIsDeleted)
{
    deliver(message("RegisterProp", { "hero", "count" }));
    deliver(message("RegisterProp", { "hero", "count" }));
    deliver(message("RegisterProp", { "hero", "label" }));
    deliver(message("UnregisterProp", { "hero", "label" }));
    deliver(message("UnregisterProp", { "hero", "label" }));
    delete actor;
    actor = NULL;
}

TEST_F(ActorMessageTest, TheTypeAndTheNameOfAnActor)
{
    deliver(message("GetActorIsA", { "hero", "MleActor" }));
    AtkWireMsg *reply = pipes.tool->recvMsg();
    ASSERT_NE(reply, nullptr);
    int is = 0;
    EXPECT_EQ(reply->getParam(is), 0);
    EXPECT_EQ(is, 1);
    delete reply;

    deliver(message("SetActorName", { "hero", "villain" }));
    EXPECT_STREQ(actor->getName(), "villain");
    // An actor that is not there gets an empty reply.
    deliver(message("GetActorIsA", { "hero", "MleActor" }));
    reply = pipes.tool->recvMsg();
    ASSERT_NE(reply, nullptr);
    EXPECT_EQ(reply->getDataLength(), 0);
    delete reply;
}

}  // namespace
