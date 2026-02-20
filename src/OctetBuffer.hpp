// Copyright (c) 2025 LG Electronics, Inc.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//
// SPDX-License-Identifier: Apache-2.0

#ifndef OCTET_BUFFER_HPP
#define OCTET_BUFFER_HPP

#include <string>
#include <vector>

#include "oscms_codecs_api/octet_buffer.h"

// Wrapper class for OscmsOctetBuffer
//
// The biggest advantage of this class is that it ensures the memory allocated
// with OscmsOctetBufferAlloc() is freed when the object is destroyed.
//
// Additional advantages are the useful constructors.

class OctetBuffer
{
  private:
    OscmsOctetBuffer octetBuffer;

  public:
    OctetBuffer() noexcept;
    explicit OctetBuffer(const std::vector<uint8_t> &data);
    explicit OctetBuffer(const uint8_t *data, size_t length);
    explicit OctetBuffer(const char *string);
    explicit OctetBuffer(const std::string &string);

    OctetBuffer(const OctetBuffer &other);
    OctetBuffer(OctetBuffer &&other) noexcept;
    OctetBuffer &operator=(const OctetBuffer &other);

    ~OctetBuffer();

    size_t size() const
    {
        return octetBuffer.length;
    }

    const uint8_t *data() const
    {
        return octetBuffer.data;
    }

    // Conversion functions to the underlying OscmsOctetBuffer
    OscmsOctetBuffer *c_buffer();
    const OscmsOctetBuffer *c_buffer() const;

    // Conversion functions to std::vector
    std::vector<uint8_t> to_vector() const
    {
        return std::vector<uint8_t>(octetBuffer.data, octetBuffer.data + octetBuffer.length);
    }
};

#endif
