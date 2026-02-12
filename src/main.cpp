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

#include <iostream>

#include "oscms_codecs_api/logging.h"
#include "oscms_codecs_api/octet_buffer.h"

#include "oscms_asn1c_generated/Certificate.h"
#include "oscms_asn1c_generated/Ieee1609Dot2Data.h"
#include "oscms_asn1c_generated/ScmsPdu.h"

#include "asn1c_utilities.h"

#include "OctetBuffer.hpp"
#include "parse_options.h"
#include "utils.hpp"

int main(int argc, char **argv)
{
    gengetopt_args_info args_info;

    if (options_parser(argc, argv, &args_info) != 0)
    {
        return 1;
    }

    if (args_info.help_given)
    {
        options_parser_print_help();
        return 0;
    }

    if (args_info.version_given)
    {
        options_parser_print_version();
        return 0;
    }

    if (args_info.inputs_num != 1)
    {
        options_parser_print_help();
        std::cerr << std::endl << "Error: Exactly one input file is required" << std::endl;
        return 1;
    }

    std::string input_file_name = args_info.inputs[0];

    // Limit logging from the library to Critical errors
    oscms_log_set_logger(nullptr, LOG_CRIT);

    std::vector<uint8_t> file_data;
    if (read_binary_file(input_file_name.c_str(), file_data) < 0)
    {
        return 1;
    }
    OctetBuffer octet_buffer(file_data);

    Ieee1609Dot2Data_t *content = nullptr;
    int rc = decode_and_check(octet_buffer.c_buffer(), &asn_DEF_Ieee1609Dot2Data, reinterpret_cast<void **>(&content));

    if (rc == 0)
    {
        std::cout << input_file_name << " appears to be an Ieee1609Dot2Data: Content type: ";
        switch (content->content->present)
        {
            case Ieee1609Dot2Content_PR_unsecuredData:
                std::cout << "Unsecured Data" << std::endl;
                break;

            case Ieee1609Dot2Content_PR_signedData:
                std::cout << "Signed Data" << std::endl;
                break;

            case Ieee1609Dot2Content_PR_encryptedData:
                std::cout << "Encrypted Data" << std::endl;
                break;

            case Ieee1609Dot2Content_PR_signedCertificateRequest:
                std::cout << "Signed Certificate Request" << std::endl;
                break;

            case Ieee1609Dot2Content_PR_signedX509CertificateRequest:
                std::cout << "Signed X509 Certificate Request" << std::endl;
                break;

            default:
                std::cout << "Unknown content type" << std::endl;
                break;
        }
        // asn_fprint(stderr, &asn_DEF_Ieee1609Dot2Data, content);
        ASN_STRUCT_FREE(asn_DEF_Ieee1609Dot2Data, content);
        content = nullptr;
    }
    else
    {
        ScmsPdu_t *scmspdu = nullptr;
        rc = decode_and_check(octet_buffer.c_buffer(), &asn_DEF_ScmsPdu, reinterpret_cast<void **>(&scmspdu));
        if (rc == 0)
        {
            std::cout << input_file_name << " appears to be an  SCMS PDU : Content type: ";
            // asn_fprint(stderr, &asn_DEF_ScmsPdu, scmspdu);

            switch (scmspdu->content.present)
            {
                case ScmsPdu__content_PR_aca_ee:
                    std::cout << "ACA->EE Interface PDU" << std::endl;
                    break;
                case ScmsPdu__content_PR_aca_la:
                    std::cout << "ACA->LA Interface PDU" << std::endl;
                    break;
                case ScmsPdu__content_PR_aca_ma:
                    std::cout << "ACA->MA Interface PDU" << std::endl;
                    break;
                case ScmsPdu__content_PR_aca_ra:
                    std::cout << "ACA->RA Interface PDU" << std::endl;
                    break;
                case ScmsPdu__content_PR_cert:
                    std::cout << "Certificate Management PDU" << std::endl;
                    break;
                case ScmsPdu__content_PR_eca_ee:
                    std::cout << "ECA->EE Interface PDU" << std::endl;
                    break;
                case ScmsPdu__content_PR_ee_ma:
                    std::cout << "EE->MA Interface PDU" << std::endl;
                    break;
                case ScmsPdu__content_PR_ee_ra:
                    std::cout << "EE->RA Interface PDU" << std::endl;
                    break;
                default:
                    std::cout << "Unknown content type" << std::endl;
                    break;
            }
            ASN_STRUCT_FREE(asn_DEF_ScmsPdu, scmspdu);
            scmspdu = nullptr;
        }
        else
        {
            Certificate_t *certificate = nullptr;
            rc                         = decode_and_check(
                octet_buffer.c_buffer(), &asn_DEF_Certificate, reinterpret_cast<void **>(&certificate));
            if (rc == 0)
            {
                std::cout << input_file_name << " appears to be a Certificate: Type: ";
                switch (certificate->type)
                {
                    case CertificateType_explicit:
                        std::cout << "Explicit" << std::endl;
                        break;
                    case CertificateType_implicit:
                        std::cout << "Implicit" << std::endl;
                        break;
                    default:
                        std::cout << "Unknown type" << std::endl;
                        break;
                }
                // asn_fprint(stderr, &asn_DEF_Certificate, certificate);
                ASN_STRUCT_FREE(asn_DEF_Certificate, certificate);
                certificate = nullptr;
            }
            else
            {
                std::cerr << "Failed to decode file as a known type" << std::endl;
            }
        }
    }

    // hexdump(std::cout, "File", file_data.data(), file_data.size());
    // hexdump(std::cout, "OctetBuffer", octet_buffer.data(), octet_buffer.size());

    return 0;
}
