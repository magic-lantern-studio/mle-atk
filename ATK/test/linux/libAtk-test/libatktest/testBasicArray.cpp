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

// AtkBasicArray and the typed arrays of MLE_DECLARE_ARRAY: the length and the
// capacity, insert and remove, find, assignment and allocation.

#include <string.h>
#include <type_traits>
#include <vector>

#include "gtest/gtest.h"

#include "fixtures.h"
#include "mle/AtkBasicArray.h"

namespace {

MLE_DECLARE_ARRAY(IntArray, int);
MLE_DECLARE_ARRAY(PointerArray, int *);

/** An element that is larger than a pointer. */
struct Block
{
    int a, b, c, d, e;
};
MLE_DECLARE_ARRAY(BlockArray, Block);

/** An int array that shows its capacity. */
class SpaceArray : public IntArray
{
  public:
    int space() const { return m_space; }
};

/** Add 0, 1, ... count - 1. */
void fill(IntArray &array, int count)
{
    for (int i = 0; i < count; i++)
        array.add(i);
}

/** The elements of an array, for comparison. */
std::vector<int> values(IntArray &array)
{
    std::vector<int> v;
    for (int i = 0; i < array.getLength(); i++)
        v.push_back(array[i]);
    return v;
}

typedef std::vector<int> Ints;

TEST(BasicArrayTest, ANewArrayIsEmpty)
{
    IntArray array;
    EXPECT_EQ(array.getLength(), 0);
    EXPECT_EQ(array.getBase(), nullptr);
    array.removeAll();
    EXPECT_EQ(array.getLength(), 0);
}

TEST(BasicArrayTest, AddedElementsAreReadBackInOrder)
{
    IntArray array;
    fill(array, 100);
    ASSERT_EQ(array.getLength(), 100);
    for (int i = 0; i < 100; i++)
        EXPECT_EQ(array[i], i);
}

// The new elements of append and grow are zero (AtkBasicArray.h). The memory
// is dirtied first, so that a zero is not just fresh memory.
TEST(BasicArrayTest, AppendedElementsAreZero)
{
    IntArray array;
    array.preAlloc(8);
    memset(array.getBase(), 0xAB, 8 * sizeof(int));
    array.append(4);
    EXPECT_EQ(values(array), Ints(4, 0));
    array.grow(8);
    EXPECT_EQ(values(array), Ints(8, 0));
}

TEST(BasicArrayTest, GrowDoesNotShorten)
{
    IntArray array;
    fill(array, 5);
    array.grow(2);
    EXPECT_EQ(values(array), (Ints{0, 1, 2, 3, 4}));
}

TEST(BasicArrayTest, PreAllocMakesRoomWithoutChangingTheLength)
{
    SpaceArray array;
    fill(array, 3);
    array.preAlloc(100);
    EXPECT_GE(array.space(), 100);
    EXPECT_EQ(values(array), (Ints{0, 1, 2}));
    void *base = array.getBase();
    for (int i = 3; i < 100; i++)
        array.add(i);
    EXPECT_EQ(array.getBase(), base);
}

TEST(BasicArrayTest, ShrinkCutsTheEndAndTheArrayCanGrowAgain)
{
    IntArray array;
    fill(array, 20);
    array.shrink(2);
    EXPECT_EQ(values(array), (Ints{0, 1}));
    array.removeAll();
    EXPECT_EQ(array.getLength(), 0);
    fill(array, 3);
    EXPECT_EQ(values(array), (Ints{0, 1, 2}));
}

TEST(BasicArrayTest, InsertAtTheStartMiddleAndEnd)
{
    IntArray array;
    fill(array, 4);
    array.insert(0);
    EXPECT_EQ(values(array), (Ints{0, 0, 1, 2, 3}));
    array.insert(3, 2);
    EXPECT_EQ(values(array), (Ints{0, 0, 1, 0, 0, 2, 3}));
    array.insert(7);
    EXPECT_EQ(values(array), (Ints{0, 0, 1, 0, 0, 2, 3, 0}));
}

TEST(BasicArrayTest, InsertMovesALongTail)
{
    IntArray array;
    fill(array, 100);
    array.insert(1, 3);
    ASSERT_EQ(array.getLength(), 103);
    EXPECT_EQ(array[0], 0);
    EXPECT_EQ(array[1], 0);
    EXPECT_EQ(array[3], 0);
    for (int i = 4; i < 103; i++)
        ASSERT_EQ(array[i], i - 3);
}

TEST(BasicArrayTest, InsertPastTheEndFillsWithZeros)
{
    IntArray array;
    array.preAlloc(8);
    memset(array.getBase(), 0xAB, 8 * sizeof(int));
    int one = 1;
    array.add(one);
    array.insert(4, 2);
    EXPECT_EQ(values(array), (Ints{1, 0, 0, 0, 0, 0}));
}

TEST(BasicArrayTest, RemoveAtTheStartMiddleAndEnd)
{
    IntArray array;
    fill(array, 8);
    array.remove(0);
    EXPECT_EQ(values(array), (Ints{1, 2, 3, 4, 5, 6, 7}));
    array.remove(2, 2);
    EXPECT_EQ(values(array), (Ints{1, 2, 5, 6, 7}));
    array.remove(4);
    EXPECT_EQ(values(array), (Ints{1, 2, 5, 6}));
    array.remove(0, 4);
    EXPECT_EQ(array.getLength(), 0);
}

TEST(BasicArrayTest, RemoveMovesALongTail)
{
    IntArray array;
    fill(array, 100);
    array.remove(1, 3);
    ASSERT_EQ(array.getLength(), 97);
    for (int i = 1; i < 97; i++)
        ASSERT_EQ(array[i], i + 3);
}

TEST(BasicArrayTest, AddBeforePutsTheElementAtTheIndex)
{
    IntArray array;
    fill(array, 3);
    int nine = 9;
    array.addBefore(1, nine);
    EXPECT_EQ(values(array), (Ints{0, 9, 1, 2}));
}

// The element to add may be one of the array, which moves when it grows.
TEST(BasicArrayTest, AnElementOfTheArrayCanBeAddedToIt)
{
    IntArray array;
    int seven = 7;
    array.add(seven);
    for (int i = 0; i < 50; i++)
        array.add(array[0]);
    EXPECT_EQ(values(array), Ints(51, 7));
}

TEST(BasicArrayTest, AnElementOfTheArrayCanBeAddedBeforeAnother)
{
    IntArray array;
    fill(array, 3);
    array.addBefore(0, array[2]);
    EXPECT_EQ(values(array), (Ints{2, 0, 1, 2}));
}

// By value, as the player uses it, on an array of pointers. (On an array of
// int, remove(value) does not compile: it could be remove(index).)
TEST(BasicArrayTest, FindAndRemoveByValue)
{
    int numbers[6];
    PointerArray array;
    for (int i = 0; i < 5; i++)
    {
        int *p = &numbers[i];
        array.add(p);
    }
    int *three = &numbers[3], *absent = &numbers[5];
    EXPECT_EQ(array.find(three), 3);
    EXPECT_EQ(array.find(absent), -1);
    array.remove(three);
    ASSERT_EQ(array.getLength(), 4);
    EXPECT_EQ(array[2], &numbers[2]);
    EXPECT_EQ(array[3], &numbers[4]);
}

TEST(BasicArrayTest, ElementsOfAnySizeAreKeptWhole)
{
    BlockArray array;
    for (int i = 0; i < 20; i++)
    {
        Block block = { i, i + 1, i + 2, i + 3, i + 4 };
        array.add(block);
    }
    array.remove(0);
    array.insert(1);
    ASSERT_EQ(array.getLength(), 20);
    EXPECT_EQ(array[0].a, 1);
    EXPECT_EQ(array[1].e, 0);
    EXPECT_EQ(array[2].e, 6);
    EXPECT_EQ(array[19].e, 23);
    Block wanted = { 5, 6, 7, 8, 9 };
    EXPECT_EQ(array.find(wanted), 5);
}

TEST(BasicArrayTest, AssignmentCopiesTheElementsAndNotTheStorage)
{
    IntArray source, copy;
    fill(source, 10);
    copy = source;
    EXPECT_EQ(values(copy), values(source));
    EXPECT_NE(copy.getBase(), source.getBase());
    copy[0] = 99;
    EXPECT_EQ(source[0], 0);
}

// The destination has far more room than the source.
TEST(BasicArrayTest, AssignmentToALongerArray)
{
    IntArray source, copy;
    fill(source, 2);
    fill(copy, 1000);
    copy = source;
    EXPECT_EQ(values(copy), (Ints{0, 1}));
    copy.append(1);
    EXPECT_EQ(values(copy), (Ints{0, 1, 0}));
}

TEST(BasicArrayTest, AssignmentOfAnEmptyArrayAndToItself)
{
    IntArray empty, other, array;
    other = empty;
    EXPECT_EQ(other.getLength(), 0);
    fill(array, 3);
    IntArray &same = array;
    array = same;
    EXPECT_EQ(values(array), (Ints{0, 1, 2}));
    array = empty;
    EXPECT_EQ(array.getLength(), 0);
}

// A copy of an array would share its storage and free it twice.
TEST(BasicArrayTest, AnArrayCannotBeCopyConstructed)
{
    EXPECT_FALSE(std::is_copy_constructible<IntArray>::value);
}

TEST(BasicArrayTest, ArraysCanBeMadeWithNew)
{
    IntArray *one = new IntArray;
    fill(*one, 3);
    delete one;
    IntArray *many = new IntArray[3];
    fill(many[2], 3);
    EXPECT_EQ(many[2].getLength(), 3);
    delete[] many;
}

#if defined(MLE_DEBUG)

void indexPastTheEnd()
{
    IntArray array;
    fill(array, 2);
    array[2] = 0;
}

void negativeIndex()
{
    IntArray array;
    fill(array, 2);
    array[-1] = 0;
}

void removePastTheEnd()
{
    IntArray array;
    fill(array, 2);
    array.remove(1, 2);
}

void removeAValueThatIsNotThere()
{
    int one = 1;
    int *absent = &one;
    PointerArray array;
    array.remove(absent);
}

/** The child ended because of an assertion and not by returning. */
bool failed(const ChildResult &r)
{
    return !r.exited || r.code != 0;
}

TEST(BasicArrayTest, WrongIndexesAreAssertions)
{
    EXPECT_TRUE(failed(runInChild(indexPastTheEnd)));
    EXPECT_TRUE(failed(runInChild(negativeIndex)));
    EXPECT_TRUE(failed(runInChild(removePastTheEnd)));
    EXPECT_TRUE(failed(runInChild(removeAValueThatIsNotThere)));
}

#endif /* MLE_DEBUG */

}  // namespace
