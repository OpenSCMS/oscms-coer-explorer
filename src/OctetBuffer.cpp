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

#include <cstring>
#include <stdexcept>

#include "OctetBuffer.hpp"

OctetBuffer::OctetBuffer() noexcept : octetBuffer()
{
    oscms_octet_buffer_init(c_buffer());
}

OctetBuffer::OctetBuffer(const std::vector<uint8_t> &data) : octetBuffer()
{
    if (oscms_octet_buffer_init_from_buffer(c_buffer(), data.data(), data.size()) < 0)
    {
        throw std::runtime_error("Failed to initialize OctetBuffer from vector");
    }
}

OctetBuffer::OctetBuffer(const uint8_t *data, size_t length) : octetBuffer()
{
    if (oscms_octet_buffer_init_from_buffer(c_buffer(), data, length) != 0)
    {
        throw std::runtime_error("Failed to initialize OctetBuffer from buffer");
    }
}

OctetBuffer::OctetBuffer(const char *string) : octetBuffer()
{
    if (oscms_octet_buffer_init_from_buffer(c_buffer(), reinterpret_cast<const uint8_t *>(string), strlen(string)) != 0)
    {
        throw std::runtime_error("Failed to initialize OctetBuffer from string");
    }
}

OctetBuffer::OctetBuffer(const std::string &string) : octetBuffer()
{
    if (oscms_octet_buffer_init_from_buffer(
            c_buffer(), reinterpret_cast<const uint8_t *>(string.c_str()), string.length()) != 0)
    {
        throw std::runtime_error("Failed to initialize OctetBuffer from string");
    }
}

// Copy constructor, move constructor, and assignment operator
OctetBuffer::OctetBuffer(const OctetBuffer &other) : octetBuffer()
{
    if (oscms_octet_buffer_init_from_buffer(c_buffer(), other.c_buffer()->data, other.c_buffer()->length) != 0)
    {
        throw std::runtime_error("Failed to initialize OctetBuffer from OctetBuffer");
    }
}

OctetBuffer &OctetBuffer::operator=(const OctetBuffer &other)
{
    oscms_empty_octet_buffer(this->c_buffer());

    if (oscms_octet_buffer_init_from_buffer(this->c_buffer(), other.c_buffer()->data, other.c_buffer()->length) != 0)
    {
        throw std::runtime_error("Failed to copyOctetBuffer from OctetBuffer");
    }
    return *this;
}

OctetBuffer::OctetBuffer(OctetBuffer &&other) noexcept : octetBuffer(other.octetBuffer)
{
    other.octetBuffer.data   = nullptr;
    other.octetBuffer.length = 0;
}

OctetBuffer::~OctetBuffer()
{
    oscms_empty_octet_buffer(this->c_buffer());
}

OscmsOctetBuffer *OctetBuffer::c_buffer()
{
    return &octetBuffer;
}

const OscmsOctetBuffer *OctetBuffer::c_buffer() const
{
    return &octetBuffer;
}
