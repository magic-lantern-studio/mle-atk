// The signal handlers of a player: installed by MlePlayer::create, with the
// previous handlers saved. Each test runs in a child process, because create
// redirects stdout and stderr.

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <gtest/gtest.h>

#include "mle/MlePlayer.h"

namespace {

const int kSignals[] = { SIGBUS, SIGSEGV, SIGABRT, SIGSYS };

void previousHandler(int) { _exit(42); }

void setHandlers(void (*handler)(int))
{
    for (int s : kSignals) signal(s, handler);
}

bool handlersAre(void (*handler)(int))
{
    for (int s : kSignals) {
        struct sigaction now;
        sigaction(s, NULL, &now);
        if (now.sa_handler != handler) return false;
    }
    return true;
}

// A player whose error descriptor is the stderr of the test.
MlePlayer *createPlayer()
{
    int toPlayer[2], toTool[2];
    if (pipe(toPlayer) || pipe(toTool)) _exit(1);
    char write[16], read[16], error[16];
    snprintf(write, sizeof(write), "%d", toTool[1]);
    snprintf(read, sizeof(read), "%d", toPlayer[0]);
    snprintf(error, sizeof(error), "%d", dup(2));
    char name[] = "player", id[] = "0x1";
    char *argv[] = { name, write, read, error, id };
    return MlePlayer::create(5, argv);
}

void check(bool condition, int code)
{
    if (!condition) _exit(code);
}

TEST(PlayerSignalTest, ConstructorLeavesTheHandlers)
{
    EXPECT_EXIT({
        setHandlers(previousHandler);
        MlePlayer *player = new MlePlayer(NULL, NULL);
        check(handlersAre(previousHandler), 1);
        delete player;
        _exit(0);
    }, testing::ExitedWithCode(0), "");
}

TEST(PlayerSignalTest, DeletingThePlayerRestoresThePreviousHandlers)
{
    EXPECT_EXIT({
        setHandlers(previousHandler);
        MlePlayer *first = createPlayer();
        check(!handlersAre(previousHandler), 1);
        MlePlayer *second = createPlayer();
        delete second;
        check(!handlersAre(previousHandler), 2);
        delete first;
        check(handlersAre(previousHandler), 3);
        _exit(0);
    }, testing::ExitedWithCode(0), "");
}

TEST(PlayerSignalTest, AFatalSignalIsReportedAndAborts)
{
    EXPECT_EXIT({
        setHandlers(SIG_DFL);
        createPlayer();
        raise(SIGSEGV);
        _exit(0);
    }, testing::KilledBySignal(SIGABRT), "Player caught signal 11");
}

TEST(PlayerSignalTest, ThePreviousAbortHandlerGetsTheAbort)
{
    EXPECT_EXIT({
        setHandlers(previousHandler);
        createPlayer();
        raise(SIGSEGV);
        _exit(0);
    }, testing::ExitedWithCode(42), "Player caught signal 11");
}

}
