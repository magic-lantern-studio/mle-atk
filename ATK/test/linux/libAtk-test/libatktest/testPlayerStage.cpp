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

// What the messages of the player do to a stage and its sets. These need a
// display (Xvfb in CI) and the stage and sets of mle-parts; the stage renders
// offscreen.

#include <stdio.h>
#include <string.h>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "gtest/gtest.h"

#include "fixtures.h"
// After gtest: they include Xlib, whose macros (None, Bool) gtest also uses.
#include "math/scalar.h"
#include "math/transfrm.h"
#include "mle/MleDirector.h"
#include "mle/MleScheduler.h"
#include "mle/MleEventDispatcher.h"
#include "mle/Dwp.h"
#include "mle/MleActor.h"
#include "mle/MleActorClass.h"
#include "mle/MleGroup.h"
#include "mle/MleScene.h"
#include "mle/MleSet.h"
#include "mle/iv3dset.h"
#include "mle/ivstage.h"
#include "mle/AtkWireMsg.h"
#include "mle/MlePlayer.h"
#include "mle/mlLoaders.h"
#include "mle/MleLoader.h"
#include "mle/DwpGroup.h"
#include "mle/DwpScene.h"
#include "mle/DwpMediaRef.h"
#include "mle/DwpSet.h"
#include "mle/player.h"
#include "messages.h"

// What the loaders ask the tool through, as the rehearsal player sets it.
static MlePlayer *g_toolPlayer = NULL;

static MleDwpItem *askGroup(const char *name)
{
    return g_toolPlayer->sendGetWorkprintGroup(name);
}

static MleDwpItem *askScene(const char *name)
{
    return g_toolPlayer->sendGetWorkprintScene(name);
}

static MleDwpItem *askMediaRef(const char *name)
{
    return g_toolPlayer->sendGetWorkprintMediaRef(name);
}

static MleDwpItem *askSet(const char *name)
{
    return g_toolPlayer->sendGetWorkprintSet(name);
}

// An actor with one property, to be loaded, watched and unloaded.
class CountActor : public MleActor
{
    MLE_ACTOR_HEADER(CountActor);

  public:
    CountActor() : count(7) {}

    static void getProperty(MleObject *object, const char *, unsigned char **value)
    {
        *(int *)value = ((CountActor *)object)->count;
    }
    static void setProperty(MleObject *object, const char *, unsigned char *value)
    {
        ((CountActor *)object)->count = *(int *)value;
    }

    int count;
};

MLE_ACTOR_SOURCE(CountActor, MleActor)

void CountActor::initClass()
{
    mleRegisterActorClass(CountActor, MleActor);
    mleRegisterActorMember(CountActor, count, int);
}

namespace {

// A workprint on the wire starts with this line.
const char *const kHeader = "#DWP 1.0 ascii\n";

// A title with a stage, a 3D set named "stageSet" and a player.
class PlayerStageDisplayTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        static bool initialized = false;
        if (!initialized)
        {
            mleDwpInit();
            CountActor::initClass();
            initialized = true;
        }
        // As a title does.
        director = new MleDirector();
        memset(director, 0, sizeof(MleDirector));
        director->m_theScheduler = new MleScheduler();
        director->m_theScheduler->init();
        director->m_theEventMgr = new MleEventDispatcher();
        g_theTitle = director;

        stage = new MleIvStage;
        stage->setOffscreen(TRUE);
        stage->init();

        set = new Mle3dSet;
        set->init();
        set->registerInstance("stageSet");
        set->setName("stageSet");

        player = new MlePlayer(pipes.releasePlayer(), NULL);
    }
    void TearDown() override
    {
        delete player;
        delete set;
        delete stage;
        delete director->m_theEventMgr;
        delete director->m_theScheduler;
        delete director;
        g_theTitle = NULL;
    }

    AtkWireMsg *message(const char *name,
                        std::vector<const char *> strings = {},
                        std::vector<int> ints = {})
    {
        AtkWireMsg *msg = new AtkWireMsg(NULL, name);
        for (const char *s : strings)
            msg->addParam(s);
        for (int i : ints)
            msg->addParam(i);
        return msg;
    }
    void deliver(AtkWireMsg *msg)
    {
        msg->resetParam();
        player->deliverMsg(msg);
    }
    // Delivers a message that has a reply.
    AtkWireMsg *ask(AtkWireMsg *msg)
    {
        deliver(msg);
        return pipes.tool->recvMsg();
    }
    int askInt(AtkWireMsg *msg)
    {
        AtkWireMsg *reply = ask(msg);
        int value = -999;
        if (reply)
            reply->getParam(value);
        delete reply;
        return value;
    }
    std::string askString(AtkWireMsg *msg)
    {
        AtkWireMsg *reply = ask(msg);
        char value[256] = "";
        if (reply && reply->getDataLength() > 0)
            reply->getString(value, sizeof(value));
        delete reply;
        return value;
    }

    // A message whose data is a block of bytes.
    AtkWireMsg *block(const char *name, const std::string &data, int length)
    {
        return new AtkWireMsg(NULL, name, 0, (void *)data.c_str(), length);
    }
    AtkWireMsg *block(const char *name, const std::string &data)
    {
        return block(name, data, (int)data.size() + 1);
    }
    static MleActor *find(const char *name)
    {
        return (MleActor *)MleActor::getInstanceRegistry()->find(name);
    }
    // Loads a group "group" with the actors "one" and "two"; returns the
    // number of actors that were not loaded.
    int loadGroup()
    {
        return askInt(block("LoadGroup", std::string(kHeader) +
            "( Group group MleGroup ( Actor one CountActor )"
            " ( Actor two CountActor ) )\n"));
    }

    PipePair pipes;
    MleDirector *director;
    MleIvStage *stage;
    Mle3dSet *set;
    MlePlayer *player;
};

TEST_F(PlayerStageDisplayTest, TheWindowIsSized)
{
    int w = 0, h = 0;
    deliver(message("Init", {}, { 320, 200 }));
    stage->getSize(&w, &h);
    EXPECT_EQ(w, 320);
    EXPECT_EQ(h, 200);
    deliver(message("Resize", {}, { 400, 300 }));
    stage->getSize(&w, &h);
    EXPECT_EQ(w, 400);
    EXPECT_EQ(h, 300);
}

TEST_F(PlayerStageDisplayTest, PlayAndPause)
{
    deliver(message("Play"));
    EXPECT_TRUE(player->isRunning());
    deliver(message("Pause"));
    EXPECT_FALSE(player->isRunning());
}

TEST_F(PlayerStageDisplayTest, TheBackgroundColor)
{
    float color[3] = { 0.25f, 0.5f, 0.75f };
    AtkWireMsg *msg = message("SetBackgroundColor");
    msg->addParam(color);
    deliver(msg);
    AtkWireMsg *reply = ask(message("GetBackgroundColor"));
    ASSERT_NE(reply, nullptr);
    float got[3] = { 0, 0, 0 };
    ASSERT_GT(reply->getParam(got), 0);
    EXPECT_FLOAT_EQ(got[0], 0.25f);
    EXPECT_FLOAT_EQ(got[2], 0.75f);
    delete reply;
}

TEST_F(PlayerStageDisplayTest, TheHorizonGridAndSnapping)
{
    deliver(message("SetHorizonGrid", {}, { 1 }));
    EXPECT_EQ(askInt(message("GetHorizonGrid")), 1);
    deliver(message("SetSnapping", {}, { 1 }));
    EXPECT_NE(askInt(message("GetSnapping")), -999);
    EXPECT_NE(askInt(message("HasSnappingTarget")), -999);
}

TEST_F(PlayerStageDisplayTest, TheViewerAndTheEditMode)
{
    AtkWireMsg *reply = ask(message("GetViewer"));
    EXPECT_NE(reply, nullptr);
    delete reply;
    reply = ask(message("GetEditMode"));
    EXPECT_NE(reply, nullptr);
    delete reply;
    deliver(message("SetViewer", { "nothing" }));
    deliver(message("SetEditMode", { "nothing" }));
    deliver(message("StageEditMode", {}, { 0 }));
}

TEST_F(PlayerStageDisplayTest, TheGlobalRenderMode)
{
    deliver(message("SetGlobalRenderMode", { "nothing" }));
    AtkWireMsg *reply = ask(message("GetGlobalRenderMode"));
    EXPECT_NE(reply, nullptr);
    delete reply;
}

TEST_F(PlayerStageDisplayTest, MessagesThatOnlyActOnTheStage)
{
    deliver(message("MoveToTarget"));
    deliver(message("Nudge", {}, { 0, 1 }));
    deliver(message("Refresh"));
    deliver(message("ViewAll"));
    deliver(message("ShowDecoration", {}, { 0 }));
    deliver(message("PushSet", { "stageSet" }));
    deliver(message("PopSet", { "stageSet" }));
    deliver(message("PushSetToBottom", { "stageSet" }));
    deliver(message("PopSetToTop", { "stageSet" }));
    deliver(message("PushSet", { "no such set" }));
    EXPECT_EQ(askInt(message("GetBackgroundColor")) == -999, false);
}

TEST_F(PlayerStageDisplayTest, TheFunctionsOfTheStageAndOfASet)
{
    const char *asked[][2] = {
        { "Stage", "" }, { "Set", "stageSet" }, { "Set", "no such set" },
        { "Nothing", "" } };
    for (auto &object : asked)
    {
        AtkWireMsg *reply =
            ask(message("GetFunctions", { object[0], object[1] }));
        EXPECT_NE(reply, nullptr) << object[0];
        delete reply;
        reply = ask(message("GetFunctionAttributes",
                            { object[0], object[1], "nothing" }));
        EXPECT_NE(reply, nullptr) << object[0];
        delete reply;
    }
}

TEST_F(PlayerStageDisplayTest, TheSetsAreListedAndRenamed)
{
    EXPECT_EQ(askString(message("GetSets", {}, { 0, 0 })), "stageSet");
    deliver(message("SetSetName", { "stageSet", "other" }));
    EXPECT_STREQ(set->getName(), "other");
    deliver(message("SetSetName", { "no such set", "x" }));
}

TEST_F(PlayerStageDisplayTest, TheCameraOfASet)
{
    EXPECT_EQ(askInt(message("GetPerspective", { "stageSet" })), 1);
    deliver(message("SetPerspective", { "stageSet" }, { 0 }));
    EXPECT_EQ(askInt(message("GetPerspective", { "stageSet" })), 0);
    EXPECT_EQ(askInt(message("GetPerspective", { "no such set" })), 0);

    MlTransform t;
    t.makeIdentity();
    t[3][0] = 1; t[3][1] = 2; t[3][2] = 9;
    AtkWireMsg *msg = message("SetCameraPosition", { "stageSet" });
    msg->addParam(t);
    deliver(msg);
    AtkWireMsg *reply = ask(message("GetCameraPosition", { "stageSet" }));
    ASSERT_NE(reply, nullptr);
    MlTransform got;
    ASSERT_GT(reply->getParam(got), 0);
    EXPECT_NEAR(got[3][2], 9, 1e-3);
    delete reply;
}

TEST_F(PlayerStageDisplayTest, APickOfNothingHasAnEmptyReply)
{
    AtkWireMsg *pick = message("Pick", {}, { 1, 1 });
    pick->addParam("stageSet");
    AtkWireMsg *reply = ask(pick);
    ASSERT_NE(reply, nullptr);
    EXPECT_EQ(reply->getDataLength(), 0);
    delete reply;
}

TEST_F(PlayerStageDisplayTest, AGroupIsLoadedAndUnloaded)
{
    EXPECT_EQ(loadGroup(), 0);
    ASSERT_NE(find("one"), nullptr);
    ASSERT_NE(find("two"), nullptr);

    deliver(message("UnloadActor", { "one" }));
    EXPECT_EQ(find("one"), nullptr);
    EXPECT_NE(find("two"), nullptr);
    deliver(message("UnloadGroup", { "group" }));
    EXPECT_EQ(find("two"), nullptr);

    deliver(message("UnloadActor", { "one" }));
    deliver(message("UnloadGroup", { "group" }));
}

TEST_F(PlayerStageDisplayTest, AnActorIsUnloadedWhetherOrNotTheStageIsEditing)
{
    const int modes[] = { 0, 1 };
    for (int mode : modes)
    {
        deliver(message("StageEditMode", {}, { mode }));
        loadGroup();
        deliver(message("ActivateManip", { "one" }));
        deliver(message("DeactivateManip", { "one" }));
        deliver(message("UnloadActor", { "one" }));
        deliver(message("UnloadGroup", { "group" }));
        EXPECT_EQ(find("one"), nullptr) << mode;
        EXPECT_EQ(find("two"), nullptr) << mode;
    }
    // The scene that LoadGroup made has no name.
    deliver(message("UnloadScene", { "no such scene" }));
}

TEST_F(PlayerStageDisplayTest, AMissingSetOrActorStillGetsAReply)
{
    AtkWireMsg *msg = message("Pick", {}, { 1, 1 });
    msg->addParam("no such set");
    AtkWireMsg *reply = ask(msg);
    ASSERT_NE(reply, nullptr);
    EXPECT_EQ(reply->getDataLength(), 0);
    delete reply;
    const char *missing[][2] = { { "no such set", "x" }, { "stageSet", "x" } };
    for (auto &m : missing)
    {
        reply = ask(message("GetRenderMode", { m[0], m[1] }));
        ASSERT_NE(reply, nullptr);
        EXPECT_EQ(reply->getDataLength(), 0);
        delete reply;
    }
}

TEST_F(PlayerStageDisplayTest, APropertyOfAnUnloadedActorIsForgotten)
{
    loadGroup();
    deliver(message("RegisterProp", { "one", "count" }));
    deliver(message("RegisterProp", { "two", "count" }));
    deliver(message("UnloadActor", { "one" }));
    player->notifyPropChanged();
    deliver(message("UnloadGroup", { "group" }));
    player->notifyPropChanged();
    player->sendStats(0);
    AtkWireMsg *msg = pipes.tool->recvMsg();
    ASSERT_NE(msg, nullptr);
    EXPECT_STRNE(msg->m_msgName, "PropertyChange");
    delete msg;
}

TEST_F(PlayerStageDisplayTest, AGroupThatCannotBeReadIsAnError)
{
    EXPECT_EQ(askInt(block("LoadGroup", "no header")), -1);
    EXPECT_EQ(askInt(block("LoadGroup", kHeader)), -1);
    EXPECT_EQ(askInt(block("LoadGroup",
        std::string(kHeader) + "( Scene s MleScene )\n")), -1);
    // A block that is not terminated is refused before there is a reply.
    deliver(block("LoadGroup", kHeader, 4));
    deliver(block("WorkprintItem", "no header"));
    deliver(block("WorkprintItem", kHeader));
}

TEST_F(PlayerStageDisplayTest, ASceneThatCannotBeReadIsIgnored)
{
    deliver(block("LoadScene", "no header"));
    deliver(block("LoadScene", kHeader));
    deliver(block("LoadScene", std::string(kHeader) + "( Group g MleGroup )\n"));
    deliver(block("LoadScene", kHeader, 4));
}

TEST_F(PlayerStageDisplayTest, AnActorInASet)
{
    loadGroup();
    deliver(message("PushActor", { "stageSet", "one" }));
    deliver(message("PushActorToBottom", { "stageSet", "one" }));
    deliver(message("PopActor", { "stageSet", "one" }));
    deliver(message("PopActorToTop", { "stageSet", "one" }));
    deliver(message("SetRenderMode", { "stageSet", "one", "nothing" }));
    AtkWireMsg *reply = ask(message("GetRenderMode", { "stageSet", "one" }));
    EXPECT_NE(reply, nullptr);
    delete reply;
    AtkWireMsg *msg = message("SetPosition", { "stageSet", "one" }, { 10, 10 });
    deliver(msg);
    deliver(message("ResolveEdit", { "one", "count" }));
    deliver(message("SetCamera", { "stageSet", "one" }));
    deliver(message("UnloadGroup", { "group" }));
}

TEST_F(PlayerStageDisplayTest, MovingToTheTargetWithoutASelectionDoesNothing)
{
    deliver(message("SetSnapping", {}, { 1 }));
    deliver(message("MoveToTarget"));
}

// Messages in a random order, mostly for things that exist, some of them with
// parameters missing. The player must not crash. The sequence of a seed is the
// same every time, and the message being delivered is printed.
TEST_F(PlayerStageDisplayTest, MessagesInARandomOrder)
{
    // The tool reads the replies, and answers what the player asks of it.
    // The sets that the loaders asked the tool for.
    int setsAsked = 0;
    std::thread tool([this, &setsAsked] {
        const std::string replies[] = { "", "no workprint",
            std::string(kHeader) + "( Set",
            std::string(kHeader) + "( Set loaded Mle3dSet )\n" };
        unsigned asked = 0;
        while (AtkWireMsg *msg = pipes.tool->recvMsg())
        {
            if (!strcmp(msg->m_msgName, "GetSet"))
                setsAsked++;
            if (msg->isSyncMsg())
            {
                const std::string &r = replies[asked++ % 4];
                pipes.tool->sendMsg(NULL, "Reply",
                    (void *)r.c_str(), r.empty() ? 0 : (int)r.size() + 1);
            }
            delete msg;
        }
    });
    g_toolPlayer = player;
    mlLoadersInit();
    mlInitPlayer();
    mlAddGetWorkprintGroup(askGroup);
    mlAddGetWorkprintScene(askScene);
    mlAddGetWorkprintMediaRef(askMediaRef);
    mlAddGetWorkprintSet(askSet);

    const std::string group = std::string(kHeader) +
        "( Group group MleGroup ( Actor one CountActor )"
        " ( Actor two CountActor ) )\n";
    const std::string words[] = { "stageSet", "one", "two", "group", "scene",
        "CountActor", "count", "global", "MleIvStage", "Mle3dSet", "wireframe",
        "arrow", "examiner", "renamed", "nothing", "",
        std::string(kHeader) + "5\n", group, std::string(kHeader) + "( Group" };
    const size_t kWords = sizeof(words) / sizeof(*words);
    const size_t kCount = sizeof(kMessages) / sizeof(*kMessages);

    for (unsigned seed = 1; seed <= 4; seed++)
    {
        std::mt19937 rng(seed);
        for (int n = 0; n < 1500; n++)
        {
            const Message &m = kMessages[rng() % kCount];
            // Left out, because of errors of the graphics libraries on the
            // offscreen window: a window that does not exist (an X error),
            // a change of the render mode of the SoXt viewer after a long
            // sequence (an X error), and a change of the size, after which
            // Mesa reads past its image.
            if (!strcmp(m.name, "ReparentWindow") ||
                !strcmp(m.name, "SetGlobalRenderMode") ||
                !strcmp(m.name, "Init") || !strcmp(m.name, "Resize"))
                continue;
            size_t count = strlen(m.params);
            if (count && rng() % 8 == 0)
                count = rng() % count;
            AtkWireMsg *msg = new AtkWireMsg(NULL, m.name);
            for (size_t i = 0; i < count; i++)
            {
                // The names of what exists come first in the words.
                const std::string &word =
                    words[rng() % (rng() % 2 ? 4 : kWords)];
                MlTransform t;
                memset(&t, 0, sizeof(t));
                float f[3] = { 0.1f, 0.2f, 0.3f };
                switch (m.params[i])
                {
                  case 'i': msg->addParam((int)(rng() % 700) - 50); break;
                  case 's': msg->addParam(word.c_str()); break;
                  case 't': msg->addParam(t); break;
                  case 'f': msg->addParam(f); break;
                  case 'b':
                      msg->addParam((void *)word.c_str(), (int)word.size() + 1);
                      break;
                  case 'r':
                  {
                      const std::string &data = rng() % 3 ? word : group;
                      msg->setMsgData((void *)data.c_str(), (int)data.size() + 1);
                      break;
                  }
                }
            }
            fprintf(stderr, "seed %u message %d %s\n", seed, n, m.name);
            msg->resetParam();
            player->deliverMsg(msg);
            if (n % 50 == 0)
                player->notifyPropChanged();
        }
    }

    // Closing the wire of the player ends the tool.
    mlClosePlayer();
    mlSetLoader(NULL);
    g_toolPlayer = NULL;
    delete player;
    player = NULL;
    tool.join();
    EXPECT_GT(setsAsked, 0);
}

}  // namespace
