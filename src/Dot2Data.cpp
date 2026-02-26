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

#include "oscms_codecs_api/dot2_data_encrypted.h"
#include "oscms_codecs_api/oscms_certificate.h"

#include "encrypt_data.h"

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

static OctetBuffer decrypt_payload(const Ieee1609Dot2Data_Encrypted_276P0_t *encrypted_data)
{
    OctetBuffer decrypted_payload;
    std::string private_key_file_name;
    std::string certificate_file_name;

    std::vector<uint8_t> private_key_vector;
    std::vector<uint8_t> certificate_vector;

    std::cout << "Enter the private key file name: " << std::flush;
    std::cin >> private_key_file_name;

    if (read_binary_file(private_key_file_name.c_str(), private_key_vector) != 0)
    {
        std::cerr << "Could not read private key file: " << private_key_file_name << std::endl;
        return decrypted_payload;
    }

    std::cout << "Enter the certificate file name: " << std::flush;
    std::cin >> certificate_file_name;
    if (read_binary_file(certificate_file_name.c_str(), certificate_vector) != 0)
    {
        std::cerr << "Could not read certificate file: " << certificate_file_name << std::endl;
        return decrypted_payload;
    }

    OctetBuffer private_key(private_key_vector);
    OctetBuffer raw_certificate(certificate_vector);

    OscmsCertificate certificate = {};
    if (oscms_decode_certificate(raw_certificate.c_buffer(), &certificate) != 0)
    {
        std::cerr << "Could not decode certificate" << std::endl;
        return decrypted_payload;
    }

    // Now do a shuffle to convert the codec's decoded oject to an Oscms object
    OctetBuffer encoded_object;
    if (check_and_encode(encrypted_data, &asn_DEF_Ieee1609Dot2Data_Encrypted_276P0, encoded_object.c_buffer()) != 0)
    {
        oscms_empty_certificate(&certificate);
        std::cerr << "Could not encode object" << std::endl;
        return decrypted_payload;
    }

    OscmsDot2DataEncrypted dot2_data_encrypted = {};
    if (oscms_decode_dot2_data_encrypted(
            encoded_object.c_buffer(), OSCMS_DOT2_DATA_ENCRYPTED_TYPE_UNKNOWN, &dot2_data_encrypted) != 0)
    {
        oscms_empty_certificate(&certificate);
        std::cerr << "Could not decode object" << std::endl;
        return decrypted_payload;
    }

    // Finally we can decrypt it
    if (decrypt_dot2_data_encrypted(
            &dot2_data_encrypted, private_key.c_buffer(), &certificate, decrypted_payload.c_buffer()) != 0)
    {
        oscms_empty_certificate(&certificate);
        oscms_empty_octet_buffer(decrypted_payload.c_buffer());
        oscms_empty_dot2_data_encrypted(&dot2_data_encrypted);
        std::cerr << "Could not decrypt object" << std::endl;
        return decrypted_payload;
    }

    oscms_empty_certificate(&certificate);
    oscms_empty_dot2_data_encrypted(&dot2_data_encrypted);
    return decrypted_payload;
};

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
    return std::vector<std::string>{
        "Raw Embedded Cypher text", "Decrypted Payload (need to provide key and certificate)"};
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
    else if (index == 1)
    {
        return decrypt_payload(actual_object).to_vector();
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
