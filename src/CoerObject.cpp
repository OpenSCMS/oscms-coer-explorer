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
#include <iostream>
#include <limits>
#include <utility>

#include "oscms_asn1c_generated/ScmsPdu.h"

#include "asn1c_utilities.h"

#include "CoerObject.hpp"
#include "utils.hpp"

void CoerObject::print_formatted_asn(FILE *out) const
{
    if (decoded_object && asn_type)
    {
        asn_fprint(out, asn_type, decoded_object);
    }
}

static const std::vector<std::pair<char, std::string>> user_prompts = {
    {'?', "Display this help"},
    {'q', "Stop inspecting this object or file"},
    {'Q', "Stop inspecting this object or file"},
    {'p', "Print current object to stdout"},
    {'P', "Print current object to file"},
    // {'h', "Dump current object to stdout in hex"},
    // {'H', "Dump current object to file in hex"},
    {'l', "List available sub-objects"},
    {'d', "Try and decode sub-object"},
    {'w', "Save sub-object to file as binary"},
};

static void print_help()
{
    std::cout << "Available commands:" << std::endl;
    for (const auto &p : user_prompts)
    {
        std::cout << p.first << ":\t" << p.second << std::endl;
    }
    std::cout << std::endl;
}

static void display_subobjects(const std::vector<std::string> &subobjects)
{
    std::cout << "Available sub-objects:" << std::endl;
    for (size_t i = 0; i < subobjects.size(); i++)
    {
        std::cout << i + 1 << ":\t" << subobjects[i] << std::endl;
    }
}

size_t select_subobject(const std::vector<std::string> &subobjects)
{
    size_t max_selection = subobjects.size();
    size_t selection     = 0;

    if (max_selection == 0)
    {
        std::cout << "No sub-objects available" << std::endl;
        return 0;
    }

    if (max_selection == 1)
    {
        std::cout << "Only one sub-object available, auto-selecting " << subobjects[0] << std::endl;
        return 1;
    }

    display_subobjects(subobjects);

    do
    {
        std::cout << "Select a sub-object (1-" << max_selection << ", 0 to cancel): " << std::flush;
        while (!(std::cin >> selection))
        {
            std::cout << "Invalid selection" << std::endl;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Select a sub-object (1-" << max_selection << ", 0 to cancel): " << std::flush;
        }

        if (selection > max_selection)
        {
            std::cout << "Invalid selection" << std::endl;
        }
    } while (selection > max_selection);

    return selection;
}

bool CoerObject::handle_user_requests(const std::string &prompt_start)
{
    bool done                = false;
    const std::string prefix = prompt_start + (prompt_start.empty() ? "" : ".") + get_type_name();
    const std::string prompt = prefix + " (? for help): ";

    while (!done)
    {
        std::cout << prompt << std::flush;

        char c;
        std::cin >> c;

        auto it = std::find_if(
            user_prompts.begin(),
            user_prompts.end(),
            [c](const std::pair<char, std::string> &p) { return p.first == c; });

        if (it != user_prompts.end())
        {
            // std::cout << "you selected to " << it->second << std::endl;

            switch (it->first)
            {
                case '?':
                    print_help();
                    break;

                case 'p':
                    // ensure cout is flushed before using stdout
                    std::cout << std::flush;
                    print_formatted_asn(stdout);
                    break;

                case 'P':
                {
                    std::string filename;
                    std::cout << "Enter filename: " << std::flush;
                    std::cin >> filename;

                    FILE *f = fopen(filename.c_str(), "wt");
                    if (!f)
                    {
                        std::cout << "Could not open output file: " << filename << std::endl;
                        break;
                    }
                    print_formatted_asn(f);
                    fclose(f);
                    break;
                }
                    // case 'h':
                    //     // print_hex(stdout);
                    //     break;

                    // case 'H':
                    //     // print_hex(stdout);
                    //     break;

                case 'l':
                {
                    if (!has_subobjects())
                    {
                        std::cout << "No sub-objects available" << std::endl;
                        break;
                    }
                    display_subobjects(subobjects_list());
                    break;
                }

                case 'd':
                {
                    if (!has_subobjects())
                    {
                        std::cout << "No sub-objects available" << std::endl;
                        break;
                    }

                    auto selected = select_subobject(subobjects_list());
                    if (selected == 0)
                    {
                        std::cout << "Cancelled" << std::endl;
                        break;
                    }
                    auto subobject = get_subobject(selected - 1);
                    if (subobject.empty())
                    {
                        std::cout << "Failed to get sub-object" << std::endl;
                        break;
                    }
                    void *decoded          = nullptr;
                    CoerTypeInfo file_type = {};

                    auto coer_object = evaluate_coer_data_type(OctetBuffer(subobject), decoded, file_type);
                    if (!coer_object)
                    {
                        std::cout << "Sub-object is an unknown COER data type" << std::endl;
                        break;
                    }

                    while (!coer_object.get()->handle_user_requests(prefix))
                    {
                        // Null
                    }

                    // decode_subobject();
                    break;
                }
                case 'w':
                {
                    if (!has_subobjects())
                    {
                        std::cout << "No sub-objects available" << std::endl;
                        break;
                    }

                    auto selected = select_subobject(subobjects_list());
                    if (selected == 0)
                    {
                        std::cout << "Cancelled" << std::endl;
                        break;
                    }
                    auto subobject = get_subobject(selected - 1);
                    if (subobject.empty())
                    {
                        std::cout << "Failed to get sub-object" << std::endl;
                        break;
                    }

                    std::string filename;
                    std::cout << "Enter filename: " << std::flush;
                    std::cin >> filename;

                    if (write_binary_file(filename, subobject) == 0)
                    {
                        std::cout << "Saved sub-object to " << filename << std::endl;
                    }
                    else
                    {
                        std::cout << "Failed to save sub-object to " << filename << std::endl;
                    }
                    // save_subobject();
                    break;
                }
                case 'q':
                case 'Q':
                    done = true;
                    break;

                default:
                    std::cout << "Unknown command" << std::endl;
                    print_help();
                    break;
            }
        }
        else
        {
            std::cout << "Unknown command" << std::endl;
            print_help();
        }
    }

    return true;
}

static CoerObject *create_1609_Dot2Data(void *decoded_object)
{
    const Ieee1609Dot2Data_t *ieee1609dot2data = reinterpret_cast<Ieee1609Dot2Data_t *>(decoded_object);
    switch (ieee1609dot2data->content->present)
    {
        case Ieee1609Dot2Content_PR_unsecuredData:
            return new CoerDot2DataUnsecured(decoded_object);

        case Ieee1609Dot2Content_PR_encryptedData:
            return new CoerDot2DataEncrypted(decoded_object);

        case Ieee1609Dot2Content_PR_signedData:
            return new CoerDot2DataSigned(decoded_object);

        case Ieee1609Dot2Content_PR_signedCertificateRequest:
            return new CoerDot2DataSignedCertRequest(decoded_object);

        default:
            break;
    }
    return new Coer1609Dot2Data(decoded_object);
}

CoerObjectPtr create_coer_object(const CoerTypeInfo &type_info, void *decoded_object)
{
    CoerObject *object = nullptr;
    switch (type_info.type)
    {
        case COER_DATA_TYPE_1609DOT2DATA:
            object = create_1609_Dot2Data(decoded_object);
            break;

        case COER_DATA_TYPE_SCMS_PDU:
            object = new CoerScmsPdu(decoded_object);
            break;

        case COER_DATA_TYPE_CERTIFICATE:
            object = new CoerCertificate(decoded_object);
            break;

        case COER_DATA_TYPE_SIGNED_CERTIFICATE_REQUEST:
            object = new CoerObjectSignedCertificateRequest(decoded_object);
            break;

        default:
            break;
    }

    return CoerObjectPtr(object);
}

// List of specifically known types. The order is important and should progress from more to less specialized.
//
// Thus, for example, an Ieee1609Dot2Data_Unsecured should appear before the general Ieee1609Dot2Data type.

static const CoerTypeVector known_types = {
    {COER_DATA_TYPE_1609DOT2DATA, &asn_DEF_Ieee1609Dot2Data},
    {COER_DATA_TYPE_SCMS_PDU, &asn_DEF_ScmsPdu},
    {COER_DATA_TYPE_CERTIFICATE, &asn_DEF_Certificate},
    {COER_DATA_TYPE_SIGNED_CERTIFICATE_REQUEST, &asn_DEF_SignedCertificateRequest},
};

CoerObjectPtr evaluate_coer_data_type(const OctetBuffer &encoded_data, void *&decoded_content, CoerTypeInfo &file_type)
{
    for (const auto &coer_info : known_types)
    {
        int rc =
            decode_and_check(encoded_data.c_buffer(), coer_info.asn_type, reinterpret_cast<void **>(&decoded_content));

        if (rc == 0)
        {
            file_type = coer_info;
            return create_coer_object(coer_info, decoded_content);
        }
    }

    file_type       = {COER_DATA_TYPE_UNKNOWN, nullptr};
    decoded_content = nullptr;
    return CoerObjectPtr(nullptr);
}

template <> std::vector<std::string> CoerDot2DataUnsecured::subobjects_list() const
{
    return std::vector<std::string>{"Unsecured Data"};
}

template <> std::vector<uint8_t> CoerDot2DataUnsecured::get_subobject(size_t index) const
{
    if (index == 0)
    {
        const uint8_t *unsecured_data = actual_object->content->choice.unsecuredData.buf;
        size_t unsecured_data_len     = actual_object->content->choice.unsecuredData.size;

        return std::vector<uint8_t>(unsecured_data, unsecured_data + unsecured_data_len);
    }

    return std::vector<uint8_t>();
}

template <> std::vector<std::string> CoerDot2DataEncrypted::subobjects_list() const
{
    return std::vector<std::string>{"Embedded Cypher text"};
}

template <> std::vector<uint8_t> CoerDot2DataEncrypted::get_subobject(size_t index) const
{
    if (index == 0)
    {
        const SymmetricCiphertext_t *ciphertext = &actual_object->content->choice.encryptedData.ciphertext;
        const Opaque_t *encrypted_data_buf      = ciphertext->present == SymmetricCiphertext_PR_aes128ccm
                                                      ? &ciphertext->choice.aes128ccm.ccmCiphertext
                                                      : &ciphertext->choice.sm4Ccm.ccmCiphertext;
        const uint8_t *encrypted_data           = encrypted_data_buf->buf;
        size_t encrypted_data_len               = encrypted_data_buf->size;

        return std::vector<uint8_t>(encrypted_data, encrypted_data + encrypted_data_len);
    }

    return std::vector<uint8_t>();
}

template <> std::vector<std::string> CoerDot2DataSigned::subobjects_list() const
{
    return std::vector<std::string>{"Signed Data Payload"};
}

template <> std::vector<uint8_t> CoerDot2DataSigned::get_subobject(size_t index) const
{
    if (index == 0)
    {
        // Payload is always an Ieee1609Dot2Data, but we have a decoded version so we need to re-encode it
        // before returning the result.
        const Ieee1609Dot2Data_t *payload = actual_object->content->choice.signedData->tbsData->payload->data;

        if (payload == nullptr)
        {
            std::cout << "Payload is null" << std::endl;
        }
        else
        {
            OctetBuffer encoded_payload;
            check_and_encode(payload, &asn_DEF_Ieee1609Dot2Data, encoded_payload.c_buffer());

            return encoded_payload.to_vector();
        }
    }
    else
    {
        std::cout << "Invalid index" << std::endl;
    }
    return std::vector<uint8_t>();
}

template <> std::vector<std::string> CoerDot2DataSignedCertRequest::subobjects_list() const
{
    return std::vector<std::string>{"Certificate Request"};
}

template <> std::vector<uint8_t> CoerDot2DataSignedCertRequest::get_subobject(size_t index) const
{
    if (index == 0)
    {
        const uint8_t *data = actual_object->content->choice.signedCertificateRequest.buf;
        size_t data_len     = actual_object->content->choice.signedCertificateRequest.size;

        return std::vector<uint8_t>(data, data + data_len);
    }

    return std::vector<uint8_t>();
}
