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

// AtkBasicArray: the first tests (Phase 1). Phase 2 tests it in full.

#include "gtest/gtest.h"

#include "mle/AtkBasicArray.h"

namespace {

MLE_DECLARE_ARRAY(IntArray, int);

TEST(BasicArrayTest, AddedElementsAreReadBackInOrder)
{
    IntArray array;
    EXPECT_EQ(array.getLength(), 0);
    for (int i = 0; i < 100; i++)
        array.add(i);
    ASSERT_EQ(array.getLength(), 100);
    for (int i = 0; i < 100; i++)
        EXPECT_EQ(array[i], i);
}

TEST(BasicArrayTest, RemovingAnElementClosesTheGap)
{
    IntArray array;
    for (int i = 0; i < 5; i++)
        array.add(i);
    array.remove(1);
    ASSERT_EQ(array.getLength(), 4);
    EXPECT_EQ(array[0], 0);
    EXPECT_EQ(array[1], 2);
    EXPECT_EQ(array[3], 4);
    array.removeAll();
    EXPECT_EQ(array.getLength(), 0);
}

}  // namespace
