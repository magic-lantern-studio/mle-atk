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

#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

#include "gtest/gtest.h"

#include "fixtures.h"
#include "math/transfrm.h"
#include "mle/MlePlayer.h"
#include "mle/AtkWireMsg.h"

namespace {

std::string g_called;

std::string str(const char *s) { return s ? "\"" + std::string(s) + "\"" : "NULL"; }
std::string num(int i) { return std::to_string(i); }

void called(const std::string &name, const std::vector<std::string> &args = {})
{
    g_called += name + "(";
    for (size_t i = 0; i < args.size(); i++)
        g_called += (i ? "," : "") + args[i];
    g_called += ")";
}

class Recorder : public MlePlayer
{
  public:
    Recorder(AtkWire *wire) : MlePlayer(wire, NULL) {}

    void recvInit(int w, int h) override { called("Init", {num(w), num(h)}); }
    int recvPlay() override { called("Play"); return 0; }
    int recvPause() override { called("Pause"); return 0; }
    int recvMoveToTarget() override { called("MoveToTarget"); return 0; }
    int recvNudge(int d, int n) override { called("Nudge", {num(d), num(n)}); return 0; }
    void recvFindActor(const char *a) override { called("FindActor", {str(a)}); }
    void recvGetActorPropertyNames(const char *a, const char *b) override
    { called("GetActorPropertyNames", {str(a), str(b)}); }
    void recvGetActorProperty(const char *a, const char *b, const char *c) override
    { called("GetActorProperty", {str(a), str(b), str(c)}); }
    int recvSetActorProperty(const char *a, const char *b, const char *c, void *d) override
    { called("SetActorProperty", {str(a), str(b), str(c), str((char *)d)}); return 0; }
    int recvSetActorName(char *a, char *b) override
    { called("SetActorName", {str(a), str(b)}); return 0; }
    void recvGetActorIsA(const char *a, const char *b) override
    { called("GetActorIsA", {str(a), str(b)}); }
    int recvSetTransform(char *a, MlTransform &) override
    { called("SetTransform", {str(a)}); return 0; }
    int recvGetTransform(char *a) override { called("GetTransform", {str(a)}); return 0; }
    void recvPick(char *s, int x, int y) override { called("Pick", {str(s), num(x), num(y)}); }
    void recvRefresh() override { called("Refresh"); }
    void recvFrameAdvance() override { called("FrameAdvance"); }
    void recvSetCamera(char *a, char *b) override { called("SetCamera", {str(a), str(b)}); }
    void recvLoadGroup(void *d) override { called("LoadGroup", {str((char *)d)}); }
    void recvUnloadGroup(char *a) override { called("UnloadGroup", {str(a)}); }
    void recvLoadScene(void *d) override { called("LoadScene", {str((char *)d)}); }
    void recvUnloadScene(char *a) override { called("UnloadScene", {str(a)}); }
    void recvUnloadActor(char *a) override { called("UnloadActor", {str(a)}); }
    void recvActivateManip(char *a) override { called("ActivateManip", {str(a)}); }
    void recvDeactivateManip(char *a) override { called("DeactivateManip", {str(a)}); }
    void recvQuit() override { called("Quit"); }
    void recvWorkprintItem(void *d) override { called("WorkprintItem", {str((char *)d)}); }
    void recvStageEditMode(int m) override { called("StageEditMode", {num(m)}); }
    void recvPlacementState(int m) override { called("PlacementState", {num(m)}); }
    void recvResize(int w, int h) override { called("Resize", {num(w), num(h)}); }
    void recvSetPosition(char *s, char *a, int x, int y) override
    { called("SetPosition", {str(s), str(a), num(x), num(y)}); }
    void recvResolveEdit(char *a, char *p) override { called("ResolveEdit", {str(a), str(p)}); }
    void recvGetCameraPosition(char *s) override { called("GetCameraPosition", {str(s)}); }
    void recvSetCameraPosition(char *s, MlTransform *) override
    { called("SetCameraPosition", {str(s)}); }
    void recvStartStats() override { called("StartStats"); }
    void recvEndStats() override { called("EndStats"); }
    void recvRegisterProperty(char *a, char *p) override { called("RegisterProp", {str(a), str(p)}); }
    void recvUnregisterProperty(char *a, char *p) override
    { called("UnregisterProp", {str(a), str(p)}); }
    void recvGetFunctions(char *a, char *b) override { called("GetFunctions", {str(a), str(b)}); }
    void recvGetFunctionAttributes(char *a, char *b, char *c) override
    { called("GetFunctionAttributes", {str(a), str(b), str(c)}); }
    void recvSetViewer(char *a) override { called("SetViewer", {str(a)}); }
    void recvGetViewer() override { called("GetViewer"); }
    void recvSetEditMode(char *a) override { called("SetEditMode", {str(a)}); }
    void recvGetEditMode() override { called("GetEditMode"); }
    void recvHasSnappingTarget() override { called("HasSnappingTarget"); }
    void recvGetSnapping() override { called("GetSnapping"); }
    void recvSetSnapping(int m) override { called("SetSnapping", {num(m)}); }
    void recvPushSet(char *s) override { called("PushSet", {str(s)}); }
    void recvPushSetToBottom(char *s) override { called("PushSetToBottom", {str(s)}); }
    void recvPopSet(char *s) override { called("PopSet", {str(s)}); }
    void recvPopSetToTop(char *s) override { called("PopSetToTop", {str(s)}); }
    void recvSetBackgroundColor(float *f) override
    { called("SetBackgroundColor", {num((int)f[2])}); }
    void recvGetBackgroundColor() override { called("GetBackgroundColor"); }
    void recvSetHorizonGrid(int m) override { called("SetHorizonGrid", {num(m)}); }
    void recvGetHorizonGrid() override { called("GetHorizonGrid"); }
    void recvOpenPrefsDialog() override { called("OpenPrefsDialog"); }
    void recvViewAll() override { called("ViewAll"); }
    void recvShowDecoration(int m) override { called("ShowDecoration", {num(m)}); }
    void recvPushActor(char *s, char *a) override { called("PushActor", {str(s), str(a)}); }
    void recvPushActorToBottom(char *s, char *a) override
    { called("PushActorToBottom", {str(s), str(a)}); }
    void recvPopActor(char *s, char *a) override { called("PopActor", {str(s), str(a)}); }
    void recvPopActorToTop(char *s, char *a) override { called("PopActorToTop", {str(s), str(a)}); }
    void recvSetRenderMode(char *s, char *a, char *m) override
    { called("SetRenderMode", {str(s), str(a), str(m)}); }
    void recvGetRenderMode(char *s, char *a) override { called("GetRenderMode", {str(s), str(a)}); }
    void recvSetGlobalRenderMode(char *m) override { called("SetGlobalRenderMode", {str(m)}); }
    void recvGetGlobalRenderMode() override { called("GetGlobalRenderMode"); }
    void recvGetPerspective(char *s) override { called("GetPerspective", {str(s)}); }
    void recvSetPerspective(char *s, int m) override { called("SetPerspective", {str(s), num(m)}); }
    void recvGetSets(int x, int y) override { called("GetSets", {num(x), num(y)}); }
    void recvLoadSet(const char *s) override { called("LoadSet", {str(s)}); }
    void recvSetSetName(char *a, char *b) override { called("SetSetName", {str(a), str(b)}); }
    void recvToolsInitFinished() override { called("ToolsInitFinished"); }
    void recvReparentWindow(Window w) override { called("ReparentWindow", {num((int)w)}); }
};

// A player takes the fatal signals; the tests keep what they had.
struct Player
{
    Player()
    {
        const int signals[] = { SIGBUS, SIGSEGV, SIGABRT, SIGSYS };
        struct sigaction old[4];
        for (int i = 0; i < 4; i++)
            sigaction(signals[i], NULL, &old[i]);
        player = new Recorder(pipes.releasePlayer());
        for (int i = 0; i < 4; i++)
            sigaction(signals[i], &old[i], NULL);
        g_called.clear();
    }
    ~Player() { delete player; }
    PipePair pipes;
    Recorder *player;
};

// The parameters of a message: i an int, s a string, t a transform, f three
// floats, b a block of bytes, r a string that is all of the data.
struct Message
{
    const char *name;
    const char *params;
    const char *expected;
};

const Message kMessages[] = {
    {"Init", "ii", "Init(1,2)"},
    {"Resize", "ii", "Resize(1,2)"},
    {"Play", "", "Play()"},
    {"Pause", "", "Pause()"},
    {"FrameAdvance", "", "FrameAdvance()"},
    {"Refresh", "", "Refresh()"},
    {"Quit", "", "Quit()"},
    {"ToolsInitFinished", "", "ToolsInitFinished()"},
    {"ReparentWindow", "i", "ReparentWindow(1)"},
    {"StartStats", "", "StartStats()"},
    {"EndStats", "", "EndStats()"},
    {"LoadScene", "r", "LoadScene(\"s1\")"},
    {"LoadGroup", "r", "LoadGroup(\"s1\")"},
    {"LoadSet", "s", "LoadSet(\"s1\")"},
    {"WorkprintItem", "r", "WorkprintItem(\"s1\")"},
    {"UnloadScene", "r", "UnloadScene(\"s1\")"},
    {"UnloadGroup", "r", "UnloadGroup(\"s1\")"},
    {"UnloadActor", "r", "UnloadActor(\"s1\")"},
    {"FindActor", "r", "FindActor(\"s1\")"},
    {"ActivateManip", "r", "ActivateManip(\"s1\")"},
    {"DeactivateManip", "r", "DeactivateManip(\"s1\")"},
    {"GetActorIsA", "ss", "GetActorIsA(\"s1\",\"s2\")"},
    {"SetActorName", "ss", "SetActorName(\"s1\",\"s2\")"},
    {"GetActorPropertyNames", "ss", "GetActorPropertyNames(\"s1\",\"s2\")"},
    {"GetActorProperty", "sss", "GetActorProperty(\"s1\",\"s2\",\"s3\")"},
    {"SetActorProperty", "sssb", "SetActorProperty(\"s1\",\"s2\",\"s3\",\"s4\")"},
    {"SetTransform", "st", "SetTransform(\"s1\")"},
    {"GetTransform", "s", "GetTransform(\"s1\")"},
    {"ResolveEdit", "s", "ResolveEdit(\"s1\",NULL)"},
    {"ResolveEditProperty", "ss", "ResolveEdit(\"s1\",\"s2\")"},
    {"RegisterProp", "ss", "RegisterProp(\"s1\",\"s2\")"},
    {"UnregisterProp", "ss", "UnregisterProp(\"s1\",\"s2\")"},
    {"Pick", "iis", "Pick(\"s3\",1,2)"},
    {"GetSets", "ii", "GetSets(1,2)"},
    {"SetSetName", "ss", "SetSetName(\"s1\",\"s2\")"},
    {"PushSet", "s", "PushSet(\"s1\")"},
    {"PushSetToBottom", "s", "PushSetToBottom(\"s1\")"},
    {"PopSet", "s", "PopSet(\"s1\")"},
    {"PopSetToTop", "s", "PopSetToTop(\"s1\")"},
    {"PushActor", "ss", "PushActor(\"s1\",\"s2\")"},
    {"PushActorToBottom", "ss", "PushActorToBottom(\"s1\",\"s2\")"},
    {"PopActor", "ss", "PopActor(\"s1\",\"s2\")"},
    {"PopActorToTop", "ss", "PopActorToTop(\"s1\",\"s2\")"},
    {"SetPosition", "ssii", "SetPosition(\"s1\",\"s2\",3,4)"},
    {"SetRenderMode", "sss", "SetRenderMode(\"s1\",\"s2\",\"s3\")"},
    {"GetRenderMode", "ss", "GetRenderMode(\"s1\",\"s2\")"},
    {"SetGlobalRenderMode", "s", "SetGlobalRenderMode(\"s1\")"},
    {"GetGlobalRenderMode", "", "GetGlobalRenderMode()"},
    {"SetCamera", "ss", "SetCamera(\"s1\",\"s2\")"},
    {"GetCameraPosition", "s", "GetCameraPosition(\"s1\")"},
    {"SetCameraPosition", "st", "SetCameraPosition(\"s1\")"},
    {"SetPerspective", "si", "SetPerspective(\"s1\",2)"},
    {"GetPerspective", "s", "GetPerspective(\"s1\")"},
    {"SetViewer", "s", "SetViewer(\"s1\")"},
    {"GetViewer", "", "GetViewer()"},
    {"ViewAll", "", "ViewAll()"},
    {"ShowDecoration", "i", "ShowDecoration(1)"},
    {"SetBackgroundColor", "f", "SetBackgroundColor(3)"},
    {"GetBackgroundColor", "", "GetBackgroundColor()"},
    {"SetHorizonGrid", "i", "SetHorizonGrid(1)"},
    {"GetHorizonGrid", "", "GetHorizonGrid()"},
    {"OpenPrefsDialog", "", "OpenPrefsDialog()"},
    {"StageEditMode", "i", "StageEditMode(1)"},
    {"PlacementState", "i", "PlacementState(1)"},
    {"SetEditMode", "s", "SetEditMode(\"s1\")"},
    {"GetEditMode", "", "GetEditMode()"},
    {"MoveToTarget", "", "MoveToTarget()"},
    {"Nudge", "ii", "Nudge(1,2)"},
    {"GetSnapping", "", "GetSnapping()"},
    {"SetSnapping", "i", "SetSnapping(1)"},
    {"HasSnappingTarget", "", "HasSnappingTarget()"},
    {"GetFunctions", "ss", "GetFunctions(\"s1\",\"s2\")"},
    {"GetFunctionAttributes", "sss", "GetFunctionAttributes(\"s1\",\"s2\",\"s3\")"},
};

// A message with the first count parameters; string number longOne, if any,
// is far too long.
AtkWireMsg *build(const Message &m, size_t count, int longOne = -1)
{
    AtkWireMsg *msg = new AtkWireMsg(NULL, m.name);
    for (size_t i = 0; i < count; i++)
    {
        std::string s = (int)i == longOne ? std::string(1000, 'n') : "s" + num(i + 1);
        MlTransform t;
        memset(&t, 0, sizeof(t));
        float f[3] = { 1, 2, 3 };
        switch (m.params[i])
        {
          case 'i': msg->addParam((int)i + 1); break;
          case 's': msg->addParam(s.c_str()); break;
          case 't': msg->addParam(t); break;
          case 'f': msg->addParam(f); break;
          case 'b': msg->addParam((void *)s.c_str(), (int)s.size() + 1); break;
          case 'r': msg->setMsgData((void *)"s1", 3); break;
        }
    }
    msg->resetParam();
    return msg;
}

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
