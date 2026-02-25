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

// Factory methods for creating the relevant CoerDot2Data object for an SCMS PDU and subtypes

static CoerObjectPtr create_cert_management_pdu(const ScmsPdu_t *scms_pdu)
{
    void *subobject = nullptr;

    if (scms_pdu->content.present != ScmsPdu__content_PR_cert)
    {
        std::cerr << "Not a certificate management PDU" << std::endl;
        return nullptr;
    }

    const CertManagementPdu_t *cert_pdu = &scms_pdu->content.choice.cert;
    switch (cert_pdu->present)
    {
        case CertManagementPdu_PR_certificateChain:
            asn_copy(&asn_DEF_CertificateChain, &subobject, &cert_pdu->choice.certificateChain);
            return CoerObjectPtr(new CoerCertificateChain(subobject));

        case CertManagementPdu_PR_compositeCrl:
            asn_copy(&asn_DEF_CompositeCrl, &subobject, &cert_pdu->choice.compositeCrl);
            return CoerObjectPtr(new CoerCompositeCrl(subobject));

        case CertManagementPdu_PR_multiSignedCtl:
            asn_copy(&asn_DEF_MultiSignedCtl, &subobject, &cert_pdu->choice.multiSignedCtl);
            return CoerObjectPtr(new CoerMultiSignedCtl(subobject));

        case CertManagementPdu_PR_tbsCtlSignature:
            asn_copy(&asn_DEF_ToBeSignedCtlSignature, &subobject, &cert_pdu->choice.tbsCtlSignature);
            return CoerObjectPtr(new CoerTbsCtlSignature(subobject));

        case CertManagementPdu_PR_infoStatus:
            asn_copy(&asn_DEF_CertificateManagementInfoStatus, &subobject, &cert_pdu->choice.infoStatus);
            return CoerObjectPtr(new CoerInfoStatus(subobject));

        default:
            break;
    }
    asn_copy(&asn_DEF_CertManagementPdu, &subobject, &scms_pdu->content.choice.cert);
    return CoerObjectPtr(new CoerScmsPduCertMgtPdu(subobject));
}

static CoerObjectPtr create_ee_ra_pdu(const ScmsPdu_t *scms_pdu)
{
    void *subobject = nullptr;

    if (scms_pdu->content.present != ScmsPdu__content_PR_ee_ra)
    {
        std::cerr << "Not an EE/RA PDU" << std::endl;
        return nullptr;
    }

    const EeRaInterfacePdu_t *ee_ra_pdu = &scms_pdu->content.choice.ee_ra;

    switch (ee_ra_pdu->present)
    {
        case EeRaInterfacePdu_PR_eeRaCertRequest:
            asn_copy(&asn_DEF_EeRaCertRequest, &subobject, &ee_ra_pdu->choice.eeRaCertRequest);
            return CoerObjectPtr(new CoerEeRaCertRequest(subobject));

        case EeRaInterfacePdu_PR_raEeCertAck:
            asn_copy(&asn_DEF_RaEeCertAck, &subobject, &ee_ra_pdu->choice.raEeCertAck);
            return CoerObjectPtr(new CoerEeRaCertAck(subobject));

        case EeRaInterfacePdu_PR_raEeCertInfo:
            asn_copy(&asn_DEF_RaEeCertInfo, &subobject, &ee_ra_pdu->choice.raEeCertInfo);
            return CoerObjectPtr(new CoerEeRaCertInfo(subobject));

        case EeRaInterfacePdu_PR_eeRaDownloadRequest:
            asn_copy(&asn_DEF_EeRaDownloadRequest, &subobject, &ee_ra_pdu->choice.eeRaDownloadRequest);
            return CoerObjectPtr(new CoerEeRaDownloadRequest(subobject));

        case EeRaInterfacePdu_PR_eeRaSuccessorEnrollmentCertRequest:
            asn_copy(&asn_DEF_EeEcaCertRequestSpdu, &subobject, &ee_ra_pdu->choice.eeRaSuccessorEnrollmentCertRequest);
            return CoerObjectPtr(new CoerEeRaSuccessorCertRequest(subobject));

        default:
            break;
    }

    asn_copy(&asn_DEF_EeRaInterfacePdu, &subobject, &scms_pdu->content.choice.ee_ra);
    return CoerObjectPtr(new CoerScmsPduEeRaPdu(subobject));
}

CoerObjectPtr create_ScmsPdu(void *decoded_object)
{
    const ScmsPdu_t *scms_pdu = reinterpret_cast<ScmsPdu *>(decoded_object);
    void *subobject           = nullptr;

    switch (scms_pdu->content.present)
    {
        case ScmsPdu__content_PR_aca_ee:
            asn_copy(&asn_DEF_AcaEeInterfacePdu, &subobject, &scms_pdu->content.choice.aca_ee);
            return CoerObjectPtr(new CoerScmsPduAcaEePdu(subobject));

        case ScmsPdu__content_PR_aca_la:
            asn_copy(&asn_DEF_AcaLaInterfacePdu, &subobject, &scms_pdu->content.choice.aca_la);
            return CoerObjectPtr(new CoerScmsPduAcaLaPdu(subobject));

        case ScmsPdu__content_PR_aca_ma:
            asn_copy(&asn_DEF_AcaMaInterfacePdu, &subobject, &scms_pdu->content.choice.aca_ma);
            return CoerObjectPtr(new CoerScmsPduAcaMaPdu(subobject));

        case ScmsPdu__content_PR_aca_ra:
            asn_copy(&asn_DEF_AcaRaInterfacePdu, &subobject, &scms_pdu->content.choice.aca_ra);
            return CoerObjectPtr(new CoerScmsPduAcaRaPdu(subobject));

        case ScmsPdu__content_PR_cert:
            return create_cert_management_pdu(scms_pdu);

        case ScmsPdu__content_PR_eca_ee:
            asn_copy(&asn_DEF_EcaEeInterfacePdu, &subobject, &scms_pdu->content.choice.eca_ee);
            return CoerObjectPtr(new CoerScmsPduEcaEePdu(subobject));

        case ScmsPdu__content_PR_ee_ma:
            asn_copy(&asn_DEF_EeMaInterfacePdu, &subobject, &scms_pdu->content.choice.ee_ma);
            return CoerObjectPtr(new CoerScmsPduEeMaPdu(subobject));

        case ScmsPdu__content_PR_ee_ra:
            return create_ee_ra_pdu(scms_pdu);

        case ScmsPdu__content_PR_la_ma:
            asn_copy(&asn_DEF_LaMaInterfacePdu, &subobject, &scms_pdu->content.choice.la_ma);
            return CoerObjectPtr(new CoerScmsPduLaMaPdu(subobject));

        case ScmsPdu__content_PR_la_ra:
            asn_copy(&asn_DEF_LaRaInterfacePdu, &subobject, &scms_pdu->content.choice.la_ra);
            return CoerObjectPtr(new CoerScmsPduLaRaPdu(subobject));

        case ScmsPdu__content_PR_ma_ra:
            asn_copy(&asn_DEF_MaRaInterfacePdu, &subobject, &scms_pdu->content.choice.ma_ra);
            return CoerObjectPtr(new CoerScmsPduMaRaPdu(subobject));

        default:
            break;
    }
    return CoerObjectPtr(new CoerScmsPdu(decoded_object));
}
