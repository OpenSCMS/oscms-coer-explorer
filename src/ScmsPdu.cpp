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
#include <map>
#include <utility>

#include "oscms_asn1c_generated/ScmsPdu.h"

#include "asn1c_utilities.h"

#include "CoerObject.hpp"
#include "utils.hpp"

// Maps ASN.1 type to CoerObjectPtr factory method
struct MappingKey
{
    asn_TYPE_descriptor_t *type;     // cppcheck-suppress unusedStructMember
    void *subobject;                 // cppcheck-suppress unusedStructMember
    CoerObjectPtr (*create)(void *); // cppcheck-suppress unusedStructMember
};

using TupleMap = std::map<int, MappingKey>;

// Factory methods for creating the relevant CoerDot2Data object for an SCMS PDU and subtypes

static CoerObjectPtr create_cert_management_pdu(ScmsPdu_t *scms_pdu)
{
    void *subobject = nullptr;

    if (scms_pdu->content.present != ScmsPdu__content_PR_cert)
    {
        std::cerr << "Not a certificate management PDU" << std::endl;
        return nullptr;
    }

    CertManagementPdu_t *cert_pdu = &scms_pdu->content.choice.cert;
    auto pdu_choice               = &cert_pdu->choice;

    TupleMap subtype_map = {
        {
            CertManagementPdu_PR_certificateChain,
            {
                &asn_DEF_CertificateChain,
                &pdu_choice->certificateChain,
                &CoerCertificateChain::create_instance,
            },
        },
        {
            CertManagementPdu_PR_compositeCrl,
            {
                &asn_DEF_CompositeCrl,
                &pdu_choice->compositeCrl,
                &CoerCompositeCrl::create_instance,
            },
        },
        {
            CertManagementPdu_PR_multiSignedCtl,
            {
                &asn_DEF_MultiSignedCtl,
                &pdu_choice->multiSignedCtl,
                &CoerMultiSignedCtl::create_instance,
            },
        },
        {
            CertManagementPdu_PR_tbsCtlSignature,
            {
                &asn_DEF_ToBeSignedCtlSignature,
                &pdu_choice->tbsCtlSignature,
                &CoerTbsCtlSignature::create_instance,
            },
        },
        {
            CertManagementPdu_PR_infoStatus,
            {
                &asn_DEF_CertificateManagementInfoStatus,
                &pdu_choice->infoStatus,
                &CoerInfoStatus::create_instance,
            },
        }};

    auto it = subtype_map.find(cert_pdu->present);

    if (it != subtype_map.end())
    {
        const auto value = it->second;
        asn_copy(value.type, &subobject, value.subobject);
        ASN_STRUCT_FREE(asn_DEF_ScmsPdu, scms_pdu);
        return value.create(subobject);
    }

    asn_copy(&asn_DEF_CertManagementPdu, &subobject, &scms_pdu->content.choice.cert);
    ASN_STRUCT_FREE(asn_DEF_ScmsPdu, scms_pdu);
    return CoerObjectPtr(new CoerScmsPduCertMgtPdu(subobject));
}

static CoerObjectPtr create_ee_ra_pdu(ScmsPdu_t *scms_pdu)
{
    void *subobject = nullptr;

    if (scms_pdu->content.present != ScmsPdu__content_PR_ee_ra)
    {
        std::cerr << "Not an EE/RA PDU" << std::endl;
        return nullptr;
    }

    EeRaInterfacePdu_t *ee_ra_pdu = &scms_pdu->content.choice.ee_ra;
    auto pdu_choice               = &ee_ra_pdu->choice;

    TupleMap subtype_map = {
        {
            EeRaInterfacePdu_PR_eeRaCertRequest,
            {
                &asn_DEF_EeRaCertRequest,
                &pdu_choice->eeRaCertRequest,
                &CoerEeRaCertRequest::create_instance,
            },
        },
        {
            EeRaInterfacePdu_PR_raEeCertAck,
            {
                &asn_DEF_RaEeCertAck,
                &pdu_choice->raEeCertAck,
                &CoerEeRaCertAck::create_instance,
            },
        },
        {
            EeRaInterfacePdu_PR_raEeCertInfo,
            {
                &asn_DEF_RaEeCertInfo,
                &pdu_choice->raEeCertInfo,
                &CoerEeRaCertInfo::create_instance,
            },
        },
        {
            EeRaInterfacePdu_PR_eeRaDownloadRequest,
            {
                &asn_DEF_EeRaDownloadRequest,
                &pdu_choice->eeRaDownloadRequest,
                &CoerEeRaDownloadRequest::create_instance,
            },
        },
        {
            EeRaInterfacePdu_PR_eeRaSuccessorEnrollmentCertRequest,
            {
                &asn_DEF_EeEcaCertRequestSpdu,
                &pdu_choice->eeRaSuccessorEnrollmentCertRequest,
                &CoerEeRaSuccessorCertRequest::create_instance,
            },
        },
    };

    auto it = subtype_map.find(ee_ra_pdu->present);

    if (it != subtype_map.end())
    {
        const auto value = it->second;
        asn_copy(value.type, &subobject, value.subobject);
        ASN_STRUCT_FREE(asn_DEF_ScmsPdu, scms_pdu);
        return value.create(subobject);
    }

    asn_copy(&asn_DEF_EeRaInterfacePdu, &subobject, &scms_pdu->content.choice.ee_ra);
    ASN_STRUCT_FREE(asn_DEF_ScmsPdu, scms_pdu);
    return CoerObjectPtr(new CoerScmsPduEeRaPdu(subobject));
}

CoerObjectPtr create_ScmsPdu(void *decoded_object)
{
    ScmsPdu_t *scms_pdu = reinterpret_cast<ScmsPdu_t *>(decoded_object);
    void *subobject     = nullptr;

    auto pdu_choice = &scms_pdu->content.choice;

    TupleMap subtype_map = {
        {
            ScmsPdu__content_PR_aca_ee,
            {
                &asn_DEF_AcaEeInterfacePdu,
                &pdu_choice->aca_ee,
                &CoerScmsPduAcaEePdu::create_instance,
            },
        },
        {
            ScmsPdu__content_PR_aca_la,
            {
                &asn_DEF_AcaLaInterfacePdu,
                &pdu_choice->aca_la,
                &CoerScmsPduAcaLaPdu::create_instance,
            },
        },
        {
            ScmsPdu__content_PR_aca_ma,
            {
                &asn_DEF_AcaMaInterfacePdu,
                &pdu_choice->aca_ma,
                &CoerScmsPduAcaMaPdu::create_instance,
            },
        },
        {
            ScmsPdu__content_PR_aca_ra,
            {
                &asn_DEF_AcaRaInterfacePdu,
                &pdu_choice->aca_ra,
                &CoerScmsPduAcaRaPdu::create_instance,
            },
        },
        {
            ScmsPdu__content_PR_cert,
            {
                &asn_DEF_CertManagementPdu,
                scms_pdu,
                reinterpret_cast<CoerObjectPtr (*)(void *)>(&create_cert_management_pdu),
            },
        },
        {
            ScmsPdu__content_PR_eca_ee,
            {
                &asn_DEF_EcaEeInterfacePdu,
                &pdu_choice->eca_ee,
                &CoerScmsPduEcaEePdu::create_instance,
            },
        },
        {
            ScmsPdu__content_PR_ee_ma,
            {
                &asn_DEF_EeMaInterfacePdu,
                &pdu_choice->ee_ma,
                &CoerScmsPduEeMaPdu::create_instance,
            },
        },
        {
            ScmsPdu__content_PR_ee_ra,
            {
                &asn_DEF_EeRaInterfacePdu,
                scms_pdu,
                reinterpret_cast<CoerObjectPtr (*)(void *)>(&create_ee_ra_pdu),
            },
        },
        {
            ScmsPdu__content_PR_la_ma,
            {
                &asn_DEF_LaMaInterfacePdu,
                &pdu_choice->la_ma,
                &CoerScmsPduLaMaPdu::create_instance,
            },
        },
        {
            ScmsPdu__content_PR_la_ra,
            {
                &asn_DEF_LaRaInterfacePdu,
                &pdu_choice->la_ra,
                &CoerScmsPduLaRaPdu::create_instance,
            },
        },
        {
            ScmsPdu__content_PR_ma_ra,
            {
                &asn_DEF_MaRaInterfacePdu,
                &pdu_choice->ma_ra,
                &CoerScmsPduMaRaPdu::create_instance,
            },
        },
    };

    auto it = subtype_map.find(scms_pdu->content.present);

    if (it != subtype_map.end())
    {
        const auto value = it->second;
        if (value.subobject != scms_pdu)
        {
            asn_copy(value.type, &subobject, value.subobject);
            // We've copied a subsection of the SCMS PDU, so reset it
            ASN_STRUCT_FREE(asn_DEF_ScmsPdu, scms_pdu);
        }
        else
        {
            subobject = scms_pdu;
        }
        return value.create(subobject);
    }
    return CoerObjectPtr(new CoerScmsPdu(decoded_object));
}

template <> std::vector<std::string> CoerCompositeCrl::subobjects_list() const
{
    std::vector<std::string> subobjects = {"MultiSignedCtlSpdu Payload"};

    if (actual_object->crl.list.count > 0)
    {
        size_t count = actual_object->crl.list.count;
        for (size_t i = 0; i < count; i++)
        {
            subobjects.push_back("SecuredCrl " + std::to_string(i));
        }
    }
    return subobjects;
}

template <> std::vector<uint8_t> CoerCompositeCrl::get_subobject(size_t index) const
{
    if (index == 0)
    {
        OCTET_STRING *octet_string = &actual_object->homeCtl.content->choice.unsecuredData;
        return std::vector<uint8_t>(octet_string->buf, octet_string->buf + octet_string->size);
    }
    else if (actual_object->crl.list.count > 0)
    {
        if (index <= static_cast<size_t>(actual_object->crl.list.count))
        {
            OctetBuffer encoded_crl;
            check_and_encode(actual_object->crl.list.array[index - 1], &asn_DEF_SecuredCrl, encoded_crl.c_buffer());
            return encoded_crl.to_vector();
        }
    }

    return std::vector<uint8_t>();
}

template <> std::vector<std::string> CoerMultiSignedCtl::subobjects_list() const
{
    std::vector<std::string> subobjects;
    if (actual_object->signatures.list.count > 0)
    {
        size_t count = actual_object->signatures.list.count;
        for (size_t i = 0; i < count; i++)
        {
            subobjects.push_back("CtlSignatureSpdu " + std::to_string(i));
        }
    }
    return subobjects;
}

template <> std::vector<uint8_t> CoerMultiSignedCtl::get_subobject(size_t index) const
{
    if (actual_object->signatures.list.count > 0)
    {
        if (index < static_cast<size_t>(actual_object->signatures.list.count))
        {
            OctetBuffer encoded_signature;
            check_and_encode(
                actual_object->signatures.list.array[index], &asn_DEF_CtlSignatureSpdu, encoded_signature.c_buffer());
            return encoded_signature.to_vector();
        }
    }
    return std::vector<uint8_t>();
}

template <> std::vector<std::string> CoerCertificateChain::subobjects_list() const
{
    return std::vector<std::string>{"MultiSignedCtlSpdu Payload"};
}

template <> std::vector<uint8_t> CoerCertificateChain::get_subobject(size_t index) const
{
    if (index == 0)
    {
        OCTET_STRING *octet_string = &actual_object->homeCtl.content->choice.unsecuredData;
        return std::vector<uint8_t>(octet_string->buf, octet_string->buf + octet_string->size);
    }
    return std::vector<uint8_t>();
}
