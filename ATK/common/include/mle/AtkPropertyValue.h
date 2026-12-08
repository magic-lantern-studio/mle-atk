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

// Reading the value of a property through its getter, for the players.

#ifndef __ATK_PROPERTYVALUE_H_
#define __ATK_PROPERTYVALUE_H_

#include <string.h>
#include <string>
#include <vector>

#include <math/scalar.h>
#include <math/vector.h>
#include <mle/mlArray.h>
#include <mle/mlMalloc.h>
#include <mle/MleActor.h>
#include <mle/MleActorClass.h>
#include <mle/DwpDataUnion.h>
#include <mle/DwpDatatype.h>
#include <mle/DwpOutput.h>

// What a getter gives for an array property: it assigns to an array that the
// caller has made.
template <class T>
void atkReadArray(MleObject *object, MlePropertyEntry *entry,
    const MleDwpDatatype *type, MleDwpDataUnion &data)
{
    MleArray<T> array;
    entry->getProperty(object, entry->name, (unsigned char **)&array);
    type->set(&data, &array);
}

/**
 * Read a property of an object. A getter copies the value into the memory it
 * is given (for a string, the pointer to the characters); it does not give the
 * address of the value.
 *
 * @param object The object that has the property.
 * @param member The member of the class of the object.
 * @param text Receives the value as it is written in a workprint.
 * @param bytes Receives the value as it is in memory; the characters and the
 * terminator of a string; nothing for an array.
 */
inline void atkReadProperty(MleObject *object, const MleActorMember *member,
    std::string &text, std::vector<char> &bytes)
{
    const MleDwpDatatype *type = member->getType();
    MlePropertyEntry *entry = member->getEntry();
    const char *typeName = type->getName();
    MleDwpDataUnion data;
    bytes.clear();

    if (!strcmp(typeName, "IntArray"))
        atkReadArray<int>(object, entry, type, data);
    else if (!strcmp(typeName, "FloatArray"))
        atkReadArray<float>(object, entry, type, data);
    else if (!strcmp(typeName, "ScalarArray"))
        atkReadArray<MlScalar>(object, entry, type, data);
    else if (!strcmp(typeName, "Vector3Array"))
        atkReadArray<MlVector3>(object, entry, type, data);
    else
    {
        // Doubles, so that the value is aligned.
        size_t size = type->getSize();
        if (size < sizeof(void *)) size = sizeof(void *);
        std::vector<double> value((size + sizeof(double) - 1) / sizeof(double), 0.0);
        entry->getProperty(object, entry->name, (unsigned char **)value.data());
        type->set(&data, value.data());

        const char *from = (const char *)value.data();
        size_t length = type->getSize();
        if (!strcmp(typeName, "string"))
        {
            from = *(const char **)value.data();
            length = from ? strlen(from) + 1 : 0;
        }
        bytes.assign(from, from + length);
    }

    MleDwpOutput out;
    type->write(&out, &data);
    char *buffer = NULL;
    int length = 0;
    out.getBuffer(&buffer, &length);
    text.assign(buffer ? buffer : "");
    if (buffer) mlFree(buffer);
}

#endif /* __ATK_PROPERTYVALUE_H_ */
