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

#ifndef COER_OBJECT_HPP
#define COER_OBJECT_HPP

#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "oscms_asn1c_generated/Certificate.h"
#include "oscms_asn1c_generated/Ieee1609Dot2Data-Unsecured.h"
#include "oscms_asn1c_generated/Ieee1609Dot2Data.h"
#include "oscms_asn1c_generated/ScmsPdu.h"
#include "oscms_asn1c_generated/constr_TYPE.h"

#include "OctetBuffer.hpp"

enum CoerDataType
{
    COER_DATA_TYPE_1609DOT2DATA,
    COER_DATA_TYPE_SCMS_PDU,
    COER_DATA_TYPE_CERTIFICATE,
    COER_DATA_TYPE_DOT2DATA_UNSECURED,
    COER_DATA_TYPE_DOT2DATA_SIGNED_DATA,
    COER_DATA_TYPE_DOT2DATA_ENCRYPTED_DATA,
    COER_DATA_TYPE_DOT2DATA_SIGNED_CERT_REQUEST,
    COER_DATA_TYPE_UNKNOWN,
};

struct CoerTypeInfo
{
    CoerDataType type; // cppcheck-suppress unusedStructMember
    asn_TYPE_descriptor_t *asn_type;
};

using CoerTypeVector = std::vector<CoerTypeInfo>;

class CoerObject
{
  protected:
    CoerDataType coer_type;
    asn_TYPE_descriptor_t *asn_type = nullptr;
    void *decoded_object            = nullptr;

    CoerObject(const CoerObject &rhs)            = delete;
    CoerObject &operator=(const CoerObject &rhs) = delete;

    CoerObject(CoerDataType type, asn_TYPE_descriptor_t *asn_type, void *decoded_object)
        : coer_type(type), asn_type(asn_type), decoded_object(decoded_object)
    {
        if (type >= COER_DATA_TYPE_UNKNOWN || type < 0)
        {
            throw std::runtime_error("Invalid CoerDataType");
        }
        if (!asn_type)
        {
            throw std::runtime_error("Invalid asn_TYPE_descriptor_t");
        }
        if (!decoded_object)
        {
            throw std::runtime_error("Invalid decoded_object");
        }
    }

    virtual bool has_subobjects() const
    {
        return false;
    }

  public:
    virtual ~CoerObject()
    {
        empty();
    }

    void empty()
    {
        if (decoded_object)
        {
            ASN_STRUCT_FREE(*asn_type, decoded_object);
            decoded_object = nullptr;
        }
    }

    void print_formatted_asn(FILE *out_file) const;

    // returns true if user selected to quit
    bool handle_user_requests(const std::string &prompt_start = "");

    const char *get_type_name() const
    {
        return asn_type->name;
    }
};

class Coer1609Dot2Data : public CoerObject
{
  private:
    Ieee1609Dot2Data_t *ieee1609dot2data = nullptr;

  protected:
    bool has_subobjects() const override
    {
        return true;
    }

  public:
    explicit Coer1609Dot2Data(void *decoded_object)
        : CoerObject(COER_DATA_TYPE_1609DOT2DATA, &asn_DEF_Ieee1609Dot2Data, decoded_object),
          ieee1609dot2data(reinterpret_cast<Ieee1609Dot2Data_t *>(decoded_object))
    {
    }
};

class CoerScmsPdu : public CoerObject
{
  private:
    ScmsPdu_t *scms_pdu = nullptr;

  protected:
    bool has_subobjects() const override
    {
        return true;
    }

  public:
    explicit CoerScmsPdu(void *decoded_object)
        : CoerObject(COER_DATA_TYPE_SCMS_PDU, &asn_DEF_ScmsPdu, decoded_object),
          scms_pdu(reinterpret_cast<ScmsPdu_t *>(decoded_object))
    {
    }
};

class CoerCertificate : public CoerObject
{
  private:
    Certificate_t *certificate = nullptr;

  public:
    explicit CoerCertificate(void *decoded_object)
        : CoerObject(COER_DATA_TYPE_CERTIFICATE, &asn_DEF_Certificate, decoded_object),
          certificate(reinterpret_cast<Certificate_t *>(decoded_object))
    {
    }
};

class CoerDot2DataUnsecured : public CoerObject
{
  private:
    Ieee1609Dot2Data_Unsecured_216P0_t *ieee1609dot2data_unsecured = nullptr;

  public:
    explicit CoerDot2DataUnsecured(void *decoded_object)
        : CoerObject(COER_DATA_TYPE_DOT2DATA_UNSECURED, &asn_DEF_Ieee1609Dot2Data_Unsecured_216P0, decoded_object),
          ieee1609dot2data_unsecured(reinterpret_cast<Ieee1609Dot2Data_Unsecured_216P0_t *>(decoded_object))
    {
    }
};

class CoerDot2DataEncrypted : public CoerObject
{
  private:
    Ieee1609Dot2Data_Encrypted_276P0_t *ieee1609dot2data_encrypted = nullptr;

  public:
    explicit CoerDot2DataEncrypted(void *decoded_object)
        : CoerObject(COER_DATA_TYPE_DOT2DATA_ENCRYPTED_DATA, &asn_DEF_Ieee1609Dot2Data_Encrypted_276P0, decoded_object),
          ieee1609dot2data_encrypted(reinterpret_cast<Ieee1609Dot2Data_Encrypted_276P0_t *>(decoded_object))
    {
    }
};

class CoerDot2DataSigned : public CoerObject
{
  private:
    Ieee1609Dot2Data_Signed_228P0_t *ieee1609dot2data_signed = nullptr;

  public:
    explicit CoerDot2DataSigned(void *decoded_object)
        : CoerObject(COER_DATA_TYPE_DOT2DATA_SIGNED_DATA, &asn_DEF_Ieee1609Dot2Data_Signed_228P0, decoded_object),
          ieee1609dot2data_signed(reinterpret_cast<Ieee1609Dot2Data_Signed_228P0_t *>(decoded_object))
    {
    }
};

class CoerDot2DataSignedCertRequest : public CoerObject
{
  private:
    Ieee1609Dot2Data_SignedCertRequest_290P0_t *ieee1609dot2data_signed_cert_request = nullptr;

  public:
    explicit CoerDot2DataSignedCertRequest(void *decoded_object)
        : CoerObject(
              COER_DATA_TYPE_DOT2DATA_SIGNED_CERT_REQUEST,
              &asn_DEF_Ieee1609Dot2Data_SignedCertRequest_290P0,
              decoded_object),
          ieee1609dot2data_signed_cert_request(
              reinterpret_cast<Ieee1609Dot2Data_SignedCertRequest_290P0_t *>(decoded_object))
    {
    }
};

using CoerObjectPtr = std::unique_ptr<CoerObject>;

// Factory method for creating CoerObject instances from a CoerTypeInfo object
CoerObjectPtr create_coer_object(const CoerTypeInfo &type_info, void *decoded_object);

CoerObjectPtr evaluate_coer_data_type(const OctetBuffer &encoded_data, void *&decoded_content, CoerTypeInfo &file_type);
#endif // COER_OBJECT_HPP
