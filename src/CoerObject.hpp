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
#include "oscms_asn1c_generated/CrlContents.h"
#include "oscms_asn1c_generated/Ieee1609Dot2Data-Unsecured.h"
#include "oscms_asn1c_generated/Ieee1609Dot2Data.h"
#include "oscms_asn1c_generated/ScmsPdu.h"
#include "oscms_asn1c_generated/SignedCertificateRequest.h"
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
    COER_DATA_TYPE_SIGNED_CERTIFICATE_REQUEST, // Payload for COER_DATA_TYPE_DOT2DATA_SIGNED_CERT_REQUEST
    COER_DATA_TYPE_SECURED_CRL,                // PAyload for a COER_DATA_TYPE_DOT2DATA_UNSECURED
    COER_DATA_TYPE_CRL_CONTENTS,               // PAyload for a COER_DATA_TYPE_DOT2DATA_UNSECURED

    COER_DATA_TYPE_SCMS_PDU_ACA_EE_PDU,
    COER_DATA_TYPE_SCMS_PDU_ACA_LA_PDU,
    COER_DATA_TYPE_SCMS_PDU_ACA_MA_PDU,
    COER_DATA_TYPE_SCMS_PDU_ACA_RA_PDU,

    COER_DATA_TYPE_SCMS_PDU_CERT_MGT_PDU,
    COER_DATA_TYPE_CERT_MGT_CERTIFICATE_CHAIN,
    COER_DATA_TYPE_CERT_MGT_COMPOSITE_CRL,
    COER_DATA_TYPE_CERT_MGT_MULTI_SIGNED_CTL,
    COER_DATA_TYPE_CERT_MGT_TBS_CTL_SIGNATURE,
    COER_DATA_TYPE_CERT_MGT_INFO_STATUS,

    COER_DATA_TYPE_SCMS_PDU_ECA_EE_PDU,
    COER_DATA_TYPE_SCMS_PDU_EE_MA_PDU,

    COER_DATA_TYPE_SCMS_PDU_EE_RA_PDU,
    COER_DATA_TYPE_EE_RA_PDU_CERT_REQUEST,
    COER_DATA_TYPE_EE_RA_PDU_CERT_ACK,
    COER_DATA_TYPE_EE_RA_PDU_CERT_INFO,
    COER_DATA_TYPE_EE_RA_PDU_DOWNLOAD_REQUEST,
    COER_DATA_TYPE_EE_RA_PDU_SUCCESSOR_CERT_REQUEST,

    COER_DATA_TYPE_SCMS_PDU_LA_MA_PDU,
    COER_DATA_TYPE_SCMS_PDU_LA_RA_PDU,
    COER_DATA_TYPE_SCMS_PDU_MA_RA_PDU,

    COER_DATA_TYPE_UNKNOWN,
};

class CoerObject;
using CoerObjectPtr = std::unique_ptr<CoerObject>;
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

    virtual std::vector<std::string> subobjects_list() const
    {
        return std::vector<std::string>();
    }

    virtual std::vector<uint8_t> get_subobject(size_t index) const
    {
        return std::vector<uint8_t>();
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

template <CoerDataType type, asn_TYPE_descriptor_t *asn_DEF_type, typename decoded_type>
class CoerTypedObject : public CoerObject
{
  private:
    decoded_type *actual_object = nullptr;

  public:
    explicit CoerTypedObject(void *arg_decoded_object)
        : CoerObject(type, asn_DEF_type, arg_decoded_object),
          actual_object(reinterpret_cast<decoded_type *>(arg_decoded_object))
    {
    }

    static CoerObjectPtr create_instance(void *decoded_object)
    {
        return CoerObjectPtr(new CoerTypedObject<type, asn_DEF_type, decoded_type>(decoded_object));
    }
};

template <CoerDataType type, asn_TYPE_descriptor_t *asn_DEF_type, typename decoded_type>
class CoerTypedObjectWithSubObjects : public CoerObject
{
  private:
    decoded_type *actual_object = nullptr;

  protected:
    bool has_subobjects() const override
    {
        return true;
    }

    std::vector<std::string> subobjects_list() const override;

    std::vector<uint8_t> get_subobject(size_t index) const override;

  public:
    explicit CoerTypedObjectWithSubObjects(void *arg_decoded_object)
        : CoerObject(type, asn_DEF_type, arg_decoded_object),
          actual_object(reinterpret_cast<decoded_type *>(arg_decoded_object))
    {
    }

    static CoerObjectPtr create_instance(void *decoded_object)
    {
        return CoerObjectPtr(new CoerTypedObjectWithSubObjects<type, asn_DEF_type, decoded_type>(decoded_object));
    }
};

// High level generic objects

using Coer1609Dot2Data = CoerTypedObject<COER_DATA_TYPE_1609DOT2DATA, &asn_DEF_Ieee1609Dot2Data, Ieee1609Dot2Data_t>;
using CoerScmsPdu      = CoerTypedObject<COER_DATA_TYPE_SCMS_PDU, &asn_DEF_ScmsPdu, ScmsPdu_t>;
using CoerCertificate  = CoerTypedObject<COER_DATA_TYPE_CERTIFICATE, &asn_DEF_Certificate, Certificate_t>;

// Sub types for Ieee1609Dot2Data

CoerObjectPtr create_1609_Dot2Data(void *decoded_object);

using CoerDot2DataUnsecured = CoerTypedObjectWithSubObjects<
    COER_DATA_TYPE_DOT2DATA_UNSECURED,
    &asn_DEF_Ieee1609Dot2Data_Unsecured_216P0,
    Ieee1609Dot2Data_Unsecured_216P0_t>;

using CoerDot2DataEncrypted = CoerTypedObjectWithSubObjects<
    COER_DATA_TYPE_DOT2DATA_ENCRYPTED_DATA,
    &asn_DEF_Ieee1609Dot2Data_Encrypted_276P0,
    Ieee1609Dot2Data_Encrypted_276P0_t>;

using CoerDot2DataSigned = CoerTypedObjectWithSubObjects<
    COER_DATA_TYPE_DOT2DATA_SIGNED_DATA,
    &asn_DEF_Ieee1609Dot2Data_Signed_228P0,
    Ieee1609Dot2Data_Signed_228P0_t>;

using CoerDot2DataSignedCertRequest = CoerTypedObjectWithSubObjects<
    COER_DATA_TYPE_DOT2DATA_SIGNED_CERT_REQUEST,
    &asn_DEF_Ieee1609Dot2Data_SignedCertRequest_290P0,
    Ieee1609Dot2Data_SignedCertRequest_290P0_t>;

// Subtypes for SCMS PDU

CoerObjectPtr create_ScmsPdu(void *decoded_object);

using CoerScmsPduAcaEePdu =
    CoerTypedObject<COER_DATA_TYPE_SCMS_PDU_ACA_EE_PDU, &asn_DEF_AcaEeInterfacePdu, AcaEeInterfacePdu_t>;
using CoerScmsPduAcaLaPdu =
    CoerTypedObject<COER_DATA_TYPE_SCMS_PDU_ACA_LA_PDU, &asn_DEF_AcaLaInterfacePdu, AcaLaInterfacePdu_t>;
using CoerScmsPduAcaMaPdu =
    CoerTypedObject<COER_DATA_TYPE_SCMS_PDU_ACA_MA_PDU, &asn_DEF_AcaMaInterfacePdu, AcaMaInterfacePdu_t>;
using CoerScmsPduAcaRaPdu =
    CoerTypedObject<COER_DATA_TYPE_SCMS_PDU_ACA_RA_PDU, &asn_DEF_AcaRaInterfacePdu, AcaRaInterfacePdu_t>;

using CoerScmsPduCertMgtPdu =
    CoerTypedObject<COER_DATA_TYPE_SCMS_PDU_CERT_MGT_PDU, &asn_DEF_CertManagementPdu, CertManagementPdu_t>;
using CoerScmsPduEcaEePdu =
    CoerTypedObject<COER_DATA_TYPE_SCMS_PDU_ECA_EE_PDU, &asn_DEF_EcaEeInterfacePdu, EcaEeInterfacePdu_t>;
using CoerScmsPduEeMaPdu =
    CoerTypedObject<COER_DATA_TYPE_SCMS_PDU_EE_MA_PDU, &asn_DEF_EeMaInterfacePdu, EeMaInterfacePdu_t>;
using CoerScmsPduEeRaPdu =
    CoerTypedObject<COER_DATA_TYPE_SCMS_PDU_EE_RA_PDU, &asn_DEF_EeRaInterfacePdu, EeRaInterfacePdu_t>;
using CoerScmsPduLaMaPdu =
    CoerTypedObject<COER_DATA_TYPE_SCMS_PDU_LA_MA_PDU, &asn_DEF_LaMaInterfacePdu, LaMaInterfacePdu_t>;
using CoerScmsPduLaRaPdu =
    CoerTypedObject<COER_DATA_TYPE_SCMS_PDU_LA_RA_PDU, &asn_DEF_LaRaInterfacePdu, LaRaInterfacePdu_t>;
using CoerScmsPduMaRaPdu =
    CoerTypedObject<COER_DATA_TYPE_SCMS_PDU_MA_RA_PDU, &asn_DEF_MaRaInterfacePdu, MaRaInterfacePdu_t>;

// CertManagementPdu subtypes

using CoerCertificateChain = CoerTypedObjectWithSubObjects<
    COER_DATA_TYPE_CERT_MGT_CERTIFICATE_CHAIN,
    &asn_DEF_CertificateChain,
    CertificateChain_t>;

using CoerCompositeCrl =
    CoerTypedObjectWithSubObjects<COER_DATA_TYPE_CERT_MGT_COMPOSITE_CRL, &asn_DEF_CompositeCrl, CompositeCrl_t>;

using CoerMultiSignedCtl =
    CoerTypedObjectWithSubObjects<COER_DATA_TYPE_CERT_MGT_MULTI_SIGNED_CTL, &asn_DEF_MultiSignedCtl, MultiSignedCtl_t>;

using CoerTbsCtlSignature = CoerTypedObject<
    COER_DATA_TYPE_CERT_MGT_TBS_CTL_SIGNATURE,
    &asn_DEF_ToBeSignedCtlSignature,
    ToBeSignedCtlSignature_t>;

using CoerInfoStatus = CoerTypedObject<
    COER_DATA_TYPE_CERT_MGT_INFO_STATUS,
    &asn_DEF_CertificateManagementInfoStatus,
    CertificateManagementInfoStatus_t>;

// EEeRaInterfacePdu subtypes

using CoerEeRaCertRequest =
    CoerTypedObject<COER_DATA_TYPE_EE_RA_PDU_CERT_REQUEST, &asn_DEF_EeRaCertRequest, EeRaCertRequest_t>;

using CoerEeRaCertAck = CoerTypedObject<COER_DATA_TYPE_EE_RA_PDU_CERT_ACK, &asn_DEF_RaEeCertAck, RaEeCertAck_t>;

using CoerEeRaCertInfo = CoerTypedObject<COER_DATA_TYPE_EE_RA_PDU_CERT_INFO, &asn_DEF_RaEeCertInfo, RaEeCertInfo_t>;

using CoerEeRaDownloadRequest =
    CoerTypedObject<COER_DATA_TYPE_EE_RA_PDU_DOWNLOAD_REQUEST, &asn_DEF_EeRaDownloadRequest, EeRaDownloadRequest_t>;

using CoerEeRaSuccessorCertRequest = CoerTypedObject<
    COER_DATA_TYPE_EE_RA_PDU_SUCCESSOR_CERT_REQUEST,
    &asn_DEF_EeEcaCertRequestSpdu,
    EeEcaCertRequestSpdu_t>;

// Lower level objects
using CoerObjectSignedCertificateRequest = CoerTypedObject<
    COER_DATA_TYPE_SIGNED_CERTIFICATE_REQUEST,
    &asn_DEF_SignedCertificateRequest,
    SignedCertificateRequest_t>;

using CoerSecuredCrl = CoerTypedObject<COER_DATA_TYPE_SECURED_CRL, &asn_DEF_SecuredCrl, SecuredCrl_t>;

using CoerCrlContents = CoerTypedObject<COER_DATA_TYPE_CRL_CONTENTS, &asn_DEF_CrlContents, CrlContents_t>;

CoerObjectPtr evaluate_coer_data_type(const OctetBuffer &encoded_data, void *&decoded_content);
#endif // COER_OBJECT_HPP
