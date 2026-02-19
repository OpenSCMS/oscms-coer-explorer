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

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <system_error>

#include "utils.hpp"

void hexdump(std::ostream &out_stream, const std::string &heading, const void *data, std::size_t len)
{
    const unsigned char *buf = static_cast<const unsigned char *>(data);
    if (!heading.empty())
    {
        out_stream << std::endl << "------------------------" << std::endl << heading << std::endl;
    }
    if (len == 0 || !buf)
    {
        out_stream << "(empty)" << std::endl;
        return;
    }

    char ascii[17] = {0};

    for (std::size_t i = 0; i < len; i++)
    {
        if (i % 16 == 0)
        {
            if (i != 0)
                out_stream << "|" << std::string(ascii, 16) << "|" << std::endl;
            std::copy_n("                ", 16, ascii);
            out_stream << std::hex          // Use hexadecimal base
                       << std::uppercase    // Use uppercase letters (A-F)
                       << std::setfill('0') // Set fill character to '0'
                       << std::setw(4)      // Set field width to 4
                       << i << " ";
        }

        out_stream << std::hex          // Use hexadecimal base
                   << std::uppercase    // Use uppercase letters (A-F)
                   << std::setfill('0') // Set fill character to '0'
                   << std::setw(2)      // Set field width to 2
                   << static_cast<unsigned int>(buf[i]) << " ";
        ascii[i % 16] = isprint(buf[i]) ? buf[i] : '.';
    }

    if (len % 16 != 0)
    {
        for (std::size_t i = len; (i % 16) != 0; i++)
        {
            out_stream << "   ";
        }

        out_stream << "|" << std::string(ascii, 16) << "|" << std::endl;
    }
    out_stream << std::endl << std::endl;
}

int read_binary_file(const char *filename, std::vector<uint8_t> &file_data)
{
    std::ifstream file(filename, std::ios::binary);
    if (!file)
    {
        std::cerr << "Could not open test file: " << filename << std::endl;
        return -1;
    }

    std::error_code rc;
    auto file_size = std::filesystem::file_size(filename, rc);
    if (rc)
    {
        std::cerr << "Could not get file size for " << filename << ". Error: " << rc.message() << std::endl;
        return -1;
    }

    file_data.resize(file_size);
    file.read(reinterpret_cast<char *>(file_data.data()), file_data.size());
    return 0;
}

int write_binary_file(const std::string &filename, const std::vector<uint8_t> &file_data)
{
    std::ofstream file(filename, std::ios::binary);
    if (!file)
    {
        std::cerr << "Could not open output file: " << filename << std::endl;
        return -1;
    }
    file.write(reinterpret_cast<const char *>(file_data.data()), file_data.size());
    return 0;
}
