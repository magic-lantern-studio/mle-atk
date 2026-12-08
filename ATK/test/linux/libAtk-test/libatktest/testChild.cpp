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

// The helper that runs code in a child process: the other tests rely on it to
// tell an exit, a crash and a loop apart.

#include <signal.h>
#include <unistd.h>

#include "gtest/gtest.h"

#include "fixtures.h"

namespace {

void returnsNormally() {}
void exitsWith7() { _exit(7); }
void raisesSegv() { signal(SIGSEGV, SIG_DFL); raise(SIGSEGV); }
void loopsForEver() { for (;;) pause(); }
void throws() { throw 1; }

TEST(ChildTest, ANormalReturnIsStatusZero)
{
    ChildResult r = runInChild(returnsNormally);
    EXPECT_TRUE(r.exited);
    EXPECT_EQ(r.code, 0);
}

TEST(ChildTest, AnExitStatusIsReported)
{
    ChildResult r = runInChild(exitsWith7);
    EXPECT_TRUE(r.exited);
    EXPECT_EQ(r.code, 7);
}

TEST(ChildTest, ACrashIsReportedAsItsSignal)
{
    ChildResult r = runInChild(raisesSegv);
    EXPECT_FALSE(r.exited);
    EXPECT_EQ(r.signal, SIGSEGV);
}

TEST(ChildTest, ALoopEndsAtTheTimeLimit)
{
    ChildResult r = runInChild(loopsForEver, 1);
    EXPECT_FALSE(r.exited);
    EXPECT_EQ(r.signal, SIGALRM);
}

TEST(ChildTest, AnExceptionIsReported)
{
    ChildResult r = runInChild(throws);
    EXPECT_TRUE(r.exited);
    EXPECT_EQ(r.code, kChildThrew);
}

}  // namespace
