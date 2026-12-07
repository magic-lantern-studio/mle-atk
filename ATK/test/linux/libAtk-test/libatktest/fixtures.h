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

// Test helpers: a pair of pipes that make the wire between a player and a
// tool, and a function that runs code in a child process.

#ifndef __ATK_FIXTURES_H_
#define __ATK_FIXTURES_H_

// Include Magic Lantern header files.
#include "mle/AtkWire.h"
#include "mle/AtkWireMsg.h"

/**
 * The two pipes of a wire. The player end reads what the tool end writes and
 * writes what it reads. Both ends are AtkWire objects, or, with rawTool, the
 * tool end is given as file descriptors so that a test can write a damaged
 * message, a message in pieces or nothing, and close an end at any time.
 */
class PipePair
{
  public:
    explicit PipePair(bool rawTool = false);
    ~PipePair();

    /** The wire of the player (owns its two descriptors). */
    AtkWire *player;
    /** The wire of the tool, or NULL for rawTool. */
    AtkWire *tool;
    /** For rawTool: where the tool writes to the player and reads from it. */
    int toolWriteFd;
    int toolReadFd;

    /**
     * Give the player wire to an object that deletes it (AtkWired does), so
     * that this class does not delete it again.
     */
    AtkWire *releasePlayer();

    /** Close the descriptor that the tool writes to (rawTool only). */
    void closeToolWrite();
};

/**
 * How a child process ended.
 */
struct ChildResult
{
    bool exited;     // ended by itself, with status "code"
    int code;
    int signal;      // killed by this signal (SIGALRM when it did not end in time)
};

// The status of a child whose function threw an exception.
const int kChildThrew = 125;

/**
 * Runs a function in a forked child process, with core dumps off and a time
 * limit, so that a test can check that code does not crash, exit or loop for
 * ever. The function ends the child normally when it returns.
 */
ChildResult runInChild(void (*fn)(void), unsigned int seconds = 5);

#endif /* __ATK_FIXTURES_H_ */
