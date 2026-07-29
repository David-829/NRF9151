/*
 * Copyright (c) 2023 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/*
 * This file defines the network configuration when CONFIG_SLM_AUTO_CONNECT is enabled.
 */

/* Network-specific default system mode configured by %XSYSTEMMODE (refer to AT command manual) */
sys.catm1mode,        /* LTE support */
sys.nbmode,        /* NB-IoT support */
sys.gps_flag,        /* GNSS support, also define CONFIG_MODEM_ANTENNA if not Nordic DK */
sys.lte_prefer,        /* LTE preference */
/* Network-specific default PDN configured by +CGDCONT and +CGAUTH (refer to AT command manual) */
false,    /* PDP context definition required or not */
"",       /* PDP type: "IP", "IPV6", "IPV4V6", "Non-IP" */
(char*)user.apn,       /* Access point name */
0,        /* PDP authentication protocol: 0(None), 1(PAP), 2(CHAP) */
(char*)user.apnusername,       /* PDN connection authentication username */
(char*)user.apnpassword        /* PDN connection authentication password */
