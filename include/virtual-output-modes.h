/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef LABWC_VIRTUAL_OUTPUT_MODES_H
#define LABWC_VIRTUAL_OUTPUT_MODES_H

struct wlr_output;

/* zhenn_virtual_output_manager_v1: clients give virtual outputs modes */
void virtual_output_modes_init(void);

/* Free the modes added to a virtual output; call when it is destroyed */
void virtual_output_modes_free(struct wlr_output *wlr_output);

#endif /* LABWC_VIRTUAL_OUTPUT_MODES_H */
