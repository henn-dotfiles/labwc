/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef LABWC_OUTPUT_MIRROR_H
#define LABWC_OUTPUT_MIRROR_H

/* zhenn_output_mirror_manager_v1: clients mirror outputs on others */
void output_mirror_init(void);

/* Send the current mirrors to clients; call when mirrors change */
void output_mirror_notify(void);

#endif /* LABWC_OUTPUT_MIRROR_H */
