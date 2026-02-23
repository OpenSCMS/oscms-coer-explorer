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
CoerObject *create_ScmsPdu(void *decoded_object)
{
    const ScmsPdu_t *scms_pdu = reinterpret_cast<ScmsPdu *>(decoded_object);
    void *subobject           = nullptr;

    switch (scms_pdu->content.present)
    {
        case ScmsPdu__content_PR_aca_ee:
            asn_copy(&asn_DEF_AcaEeInterfacePdu, &subobject, &scms_pdu->content.choice.aca_ee);
            return new CoerScmsPduAcaEePdu(subobject);

        case ScmsPdu__content_PR_aca_la:
            asn_copy(&asn_DEF_AcaLaInterfacePdu, &subobject, &scms_pdu->content.choice.aca_ee);
            return new CoerScmsPduAcaLaPdu(subobject);

        case ScmsPdu__content_PR_aca_ma:
            asn_copy(&asn_DEF_AcaMaInterfacePdu, &subobject, &scms_pdu->content.choice.aca_ee);
            return new CoerScmsPduAcaMaPdu(subobject);

        case ScmsPdu__content_PR_aca_ra:
            asn_copy(&asn_DEF_AcaRaInterfacePdu, &subobject, &scms_pdu->content.choice.aca_ee);
            return new CoerScmsPduAcaRaPdu(subobject);

        case ScmsPdu__content_PR_cert:
            asn_copy(&asn_DEF_CertManagementPdu, &subobject, &scms_pdu->content.choice.aca_ee);
            return new CoerScmsPduCertMgtPdu(subobject);

        case ScmsPdu__content_PR_eca_ee:
            asn_copy(&asn_DEF_EcaEeInterfacePdu, &subobject, &scms_pdu->content.choice.aca_ee);
            return new CoerScmsPduEcaEePdu(subobject);

        case ScmsPdu__content_PR_ee_ma:
            asn_copy(&asn_DEF_EeMaInterfacePdu, &subobject, &scms_pdu->content.choice.aca_ee);
            return new CoerScmsPduEeMaPdu(subobject);

        case ScmsPdu__content_PR_ee_ra:
            asn_copy(&asn_DEF_EeRaInterfacePdu, &subobject, &scms_pdu->content.choice.aca_ee);
            return new CoerScmsPduEeRaPdu(subobject);

        case ScmsPdu__content_PR_la_ma:
            asn_copy(&asn_DEF_LaMaInterfacePdu, &subobject, &scms_pdu->content.choice.aca_ee);
            return new CoerScmsPduLaMaPdu(subobject);

        case ScmsPdu__content_PR_la_ra:
            asn_copy(&asn_DEF_LaRaInterfacePdu, &subobject, &scms_pdu->content.choice.aca_ee);
            return new CoerScmsPduLaRaPdu(subobject);

        case ScmsPdu__content_PR_ma_ra:
            asn_copy(&asn_DEF_MaRaInterfacePdu, &subobject, &scms_pdu->content.choice.aca_ee);
            return new CoerScmsPduMaRaPdu(subobject);

        default:
            break;
    }
    return new CoerScmsPdu(decoded_object);
}
