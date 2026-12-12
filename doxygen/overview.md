# Overview

The **Authoring Tool Kit** (ATK) of [Magic Lantern](https://github.com/magic-lantern-studio) connects an authoring tool with a Rehearsal Player. The player runs the title in a process of its own, and the two exchange named messages over a pair of pipes. These pages describe the public headers of the Linux library of [mle-atk](https://github.com/magic-lantern-studio/mle-atk), installed in `$MLE_ROOT/include/mle`. The Windows headers are not described here.

The [architecture document](https://github.com/magic-lantern-studio/mle-atk/blob/master/ATK/doc/mle-atk-Architecture.docx) (Word) explains how the parts work together, shows the message flows as sequence diagrams and lists the messages of the player.

## Classes

| Class | Role |
|-------|------|
| AtkWire | a connection over a read and a write descriptor |
| AtkWireMsg | one message, and its parameters |
| AtkWired | a named object at one end of a wire, which delivers messages to handlers |
| AtkWireFunc | the handler of one message, built in or loaded from a plug-in |
| MlePlayer | the player end: it acts on the messages of the tool and reports stage events |
| AtkBasicArray | the array type the classes use |

## Sending a message

A tool that has started a player, with `toTool` and `toPlayer` the two pipes:

~~~~{.cpp}
#include "mle/AtkWire.h"
#include "mle/AtkWireMsg.h"

AtkWire wire(toTool[0], toPlayer[1]);   // read from the player, write to it
wire.sendMsg(NULL, "Pause");            // the destination of the player is NULL
~~~~

## The library

`libmleatk` is a shared library of the rehearsal flavor, installed in `$MLE_ROOT/lib/rehearsal` (a Debug build is `libmleatkd`). It does not record the libraries it needs, so a program that links it names them too: the [engine](https://magic-lantern-studio.github.io/mle-core-mlert/), [DWP](https://magic-lantern-studio.github.io/mle-core-dwp/), [math](https://magic-lantern-studio.github.io/mle-core-math/) and [utility](https://magic-lantern-studio.github.io/mle-core-util/) libraries, and X11.

## Unix manual pages

The same reference is available as section 3 manual pages: [download atk-man-pages.tar.gz](atk-man-pages.tar.gz). To read them:

~~~~{.sh}
mkdir -p atk-man && tar -xzf atk-man-pages.tar.gz -C atk-man
man -M "$PWD/atk-man" AtkWire
~~~~
