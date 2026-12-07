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

// AtkWired: the first tests (Phase 1). Delivery and the wire function
// registry are tested in Phase 5.

#include <string.h>

#include "gtest/gtest.h"

#include "fixtures.h"
#include "mle/AtkWired.h"

namespace {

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

}  // namespace
