// The life of a player: MlePlayer::create and its arguments, the signal
// handlers that it installs, and the destructor. A test that creates a player
// runs in a child process, because create redirects stdout and stderr.

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "mle/MlePlayer.h"

#include "fixtures.h"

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

// Whether create makes a player of these arguments (after the program name).
bool creates(std::vector<std::string> args)
{
    std::vector<char *> argv(1, const_cast<char *>("player"));
    for (std::string &a : args) argv.push_back(&a[0]);
    return MlePlayer::create((int)argv.size(), argv.data()) != NULL;
}

TEST(PlayerCreateTest, TooFewArgumentsMakeNoPlayer)
{
    EXPECT_FALSE(creates({}));
    EXPECT_FALSE(creates({ "1", "0", "2" }));
}

void createWithBadArguments()
{
    setHandlers(SIG_DFL);
    int closed = dup(0);
    close(closed);
    const std::string bad[] = { "", "x", "1x", "-1", "99999999999",
                                std::to_string(closed) };
    for (int position = 0; position < 3; position++)
        for (const std::string &value : bad) {
            std::vector<std::string> args = { "1", "0", "2", "0x1" };
            args[position] = value;
            check(!creates(args), 1 + position);
        }
    check(!creates({ "1", "0", "2", "" }), 4);
    check(!creates({ "1", "0", "2", "tool" }), 5);
    check(!creates({ "1", "0", "2", "0x1z" }), 6);
    // Nothing was closed or taken over.
    check(write(1, "", 0) == 0 && write(2, "", 0) == 0, 7);
    check(handlersAre(SIG_DFL), 8);
    _exit(0);
}

TEST(PlayerCreateTest, ABadArgumentMakesNoPlayer)
{
    EXPECT_EXIT(createWithBadArguments(), testing::ExitedWithCode(0), "");
}

TEST(PlayerCreateTest, TheDescriptorsAndTheIdentifierAreUsed)
{
    int toPlayer[2], toTool[2], errors[2];
    ASSERT_EQ(pipe(toPlayer), 0);
    ASSERT_EQ(pipe(toTool), 0);
    ASSERT_EQ(pipe(errors), 0);
    void *const id = (void *)0x7ffd12345678;

    pid_t child = fork();
    ASSERT_GE(child, 0);
    if (child == 0) {
        std::vector<std::string> args = { std::to_string(toTool[1]),
            std::to_string(toPlayer[0]), std::to_string(errors[1]), "0x7ffd12345678" };
        std::vector<char *> argv(1, const_cast<char *>("player"));
        for (std::string &a : args) argv.push_back(&a[0]);
        MlePlayer *player = MlePlayer::create(5, argv.data());
        check(player != NULL, 1);
        printf("to stdout\n");
        fflush(stdout);
        fprintf(stderr, "to stderr\n");
        player->sendStats(3);
        check(player->getWire() != NULL, 2);
        _exit(0);
    }
    close(toTool[1]);
    close(errors[1]);

    std::string output;
    char buffer[256];
    for (ssize_t n; (n = read(errors[0], buffer, sizeof(buffer))) > 0;)
        output.append(buffer, n);
    EXPECT_NE(output.find("to stdout"), std::string::npos) << output;
    EXPECT_NE(output.find("to stderr"), std::string::npos) << output;

    AtkWire tool(toTool[0], toPlayer[1]);
    AtkWireMsg *msg = tool.recvMsg();
    ASSERT_NE(msg, nullptr);
    EXPECT_EQ(static_cast<void *>(msg->m_destObj), id);
    delete msg;

    int status = -1;
    waitpid(child, &status, 0);
    EXPECT_TRUE(WIFEXITED(status) && WEXITSTATUS(status) == 0) << status;
    close(toPlayer[0]);
    close(errors[0]);
}

void createWithStderr()
{
    check(creates({ "1", "0", "2", "0x1" }), 1);
    fprintf(stderr, "still here\n");
    _exit(0);
}

TEST(PlayerCreateTest, StderrAsTheErrorDescriptorStaysOpen)
{
    EXPECT_EXIT(createWithStderr(), testing::ExitedWithCode(0), "still here");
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
