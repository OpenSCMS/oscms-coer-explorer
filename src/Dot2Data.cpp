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

// Sub types for the Ieee1609Dot2Data objects

// Factory method for creating the relevant CoerDot2Data object for an Ieee1609Dot2Data
CoerObjectPtr create_1609_Dot2Data(void *decoded_object)
{
    const Ieee1609Dot2Data_t *ieee1609dot2data = reinterpret_cast<Ieee1609Dot2Data_t *>(decoded_object);
    switch (ieee1609dot2data->content->present)
    {
        case Ieee1609Dot2Content_PR_unsecuredData:
            return CoerObjectPtr(new CoerDot2DataUnsecured(decoded_object));

        case Ieee1609Dot2Content_PR_encryptedData:
            return CoerObjectPtr(new CoerDot2DataEncrypted(decoded_object));

        case Ieee1609Dot2Content_PR_signedData:
            return CoerObjectPtr(new CoerDot2DataSigned(decoded_object));

        case Ieee1609Dot2Content_PR_signedCertificateRequest:
            return CoerObjectPtr(new CoerDot2DataSignedCertRequest(decoded_object));

        default:
            break;
    }
    return CoerObjectPtr(new Coer1609Dot2Data(decoded_object));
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
