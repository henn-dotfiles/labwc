// SPDX-License-Identifier: GPL-2.0-only
/*
 * zhenn_virtual_output_manager_v1: lets a client give a virtual (headless)
 * output a list of modes, like a monitor reports them over EDID. phone-display
 * uses it so output settings offer the phone's refresh rates.
 *
 * The headless backend never fills wlr_output.modes itself, so every mode in
 * that list was added here and is freed here when the output goes away. Modes
 * are never removed earlier: output-management clients hold on to them.
 */
#include "virtual-output-modes.h"
#include <stdlib.h>
#include <wayland-server-core.h>
#include <wlr/backend/headless.h>
#include <wlr/types/wlr_output.h>
#include <wlr/util/log.h>
#include "henn-virtual-output-unstable-v1-protocol.h"
#include "labwc.h"
#include "output.h"

#define MANAGER_VERSION 1
#define MAX_MODES 64
#define MAX_SIZE 16384

static struct wl_global *global;
static struct wl_listener on_display_destroy;

static void
handle_destroy(struct wl_client *client, struct wl_resource *resource)
{
	wl_resource_destroy(resource);
}

static void
handle_add_mode(struct wl_client *client, struct wl_resource *resource,
		const char *output_name, int32_t width, int32_t height,
		int32_t refresh, uint32_t preferred)
{
	if (width <= 0 || height <= 0 || refresh <= 0
			|| width > MAX_SIZE || height > MAX_SIZE) {
		wlr_log(WLR_ERROR, "virtual output mode %dx%d@%d rejected",
			width, height, refresh);
		return;
	}
	struct output *output = output_from_name(output_name);
	if (!output || !wlr_output_is_headless(output->wlr_output)) {
		return;
	}
	struct wlr_output *wlr_output = output->wlr_output;
	struct wlr_output_mode *mode;
	wl_list_for_each(mode, &wlr_output->modes, link) {
		if (mode->width == width && mode->height == height
				&& mode->refresh == refresh) {
			return;
		}
	}
	if (wl_list_length(&wlr_output->modes) >= MAX_MODES) {
		return;
	}
	if (preferred) {
		wl_list_for_each(mode, &wlr_output->modes, link) {
			mode->preferred = false;
		}
	}
	mode = calloc(1, sizeof(*mode));
	if (!mode) {
		return;
	}
	mode->width = width;
	mode->height = height;
	mode->refresh = refresh;
	mode->preferred = preferred;
	wl_list_insert(wlr_output->modes.prev, &mode->link);
	output_manager_update_config();
}

static const struct zhenn_virtual_output_manager_v1_interface manager_impl = {
	.destroy = handle_destroy,
	.add_mode = handle_add_mode,
};

static void
handle_bind(struct wl_client *client, void *data, uint32_t version, uint32_t id)
{
	struct wl_resource *resource = wl_resource_create(client,
		&zhenn_virtual_output_manager_v1_interface, version, id);
	if (!resource) {
		wl_client_post_no_memory(client);
		return;
	}
	wl_resource_set_implementation(resource, &manager_impl, NULL, NULL);
}

static void
handle_display_destroy(struct wl_listener *listener, void *data)
{
	wl_list_remove(&on_display_destroy.link);
	global = NULL;
}

void
virtual_output_modes_init(void)
{
	global = wl_global_create(server.wl_display,
		&zhenn_virtual_output_manager_v1_interface, MANAGER_VERSION,
		NULL, handle_bind);
	if (!global) {
		wlr_log(WLR_ERROR, "cannot create virtual-output global");
		return;
	}
	on_display_destroy.notify = handle_display_destroy;
	wl_display_add_destroy_listener(server.wl_display, &on_display_destroy);
}

void
virtual_output_modes_free(struct wlr_output *wlr_output)
{
	struct wlr_output_mode *mode, *tmp;
	wl_list_for_each_safe(mode, tmp, &wlr_output->modes, link) {
		wl_list_remove(&mode->link);
		free(mode);
	}
}
