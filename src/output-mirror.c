// SPDX-License-Identifier: GPL-2.0-only
/*
 * zhenn_output_mirror_manager_v1: lets a client mirror one output on another.
 * The mirroring itself is output_mirror_start()/output_mirror_stop() in
 * output.c; this file only translates requests and reports the mirrors.
 */
#include "output-mirror.h"
#include <strings.h>
#include <wayland-server-core.h>
#include <wlr/util/log.h>
#include "henn-output-mirror-unstable-v1-protocol.h"
#include "labwc.h"
#include "output.h"

#define MANAGER_VERSION 1

static struct wl_global *global;
static struct wl_list resources; /* wl_resource_get_link() */
static struct wl_listener on_display_destroy;

static void
send_mirrors(struct wl_resource *resource)
{
	struct output *output;
	wl_list_for_each(output, &server.outputs, link) {
		if (output->mirror.source) {
			zhenn_output_mirror_manager_v1_send_mirror(resource,
				output->wlr_output->name,
				output->mirror.source->wlr_output->name);
		}
	}
	zhenn_output_mirror_manager_v1_send_done(resource);
}

void
output_mirror_notify(void)
{
	if (!global) {
		return;
	}
	struct wl_resource *resource;
	wl_resource_for_each(resource, &resources) {
		send_mirrors(resource);
	}
}

/* Unlike output_from_name(), this also finds outputs that mirror */
static struct output *
find_output(const char *name)
{
	struct output *output;
	wl_list_for_each(output, &server.outputs, link) {
		if (output->wlr_output->name
				&& !strcasecmp(name, output->wlr_output->name)) {
			return output;
		}
	}
	return NULL;
}

static void
handle_destroy(struct wl_client *client, struct wl_resource *resource)
{
	wl_resource_destroy(resource);
}

static void
handle_mirror(struct wl_client *client, struct wl_resource *resource,
		const char *target_name, const char *source_name)
{
	struct output *target = find_output(target_name);
	struct output *source = find_output(source_name);
	if (!target || !source || !output_mirror_start(target, source)) {
		wlr_log(WLR_INFO, "cannot mirror %s on %s", source_name, target_name);
	}
}

static void
handle_stop(struct wl_client *client, struct wl_resource *resource,
		const char *target_name)
{
	struct output *target = find_output(target_name);
	if (target) {
		output_mirror_stop(target);
	}
}

static const struct zhenn_output_mirror_manager_v1_interface manager_impl = {
	.destroy = handle_destroy,
	.mirror = handle_mirror,
	.stop = handle_stop,
};

static void
handle_resource_destroy(struct wl_resource *resource)
{
	wl_list_remove(wl_resource_get_link(resource));
}

static void
handle_bind(struct wl_client *client, void *data, uint32_t version, uint32_t id)
{
	struct wl_resource *resource = wl_resource_create(client,
		&zhenn_output_mirror_manager_v1_interface, version, id);
	if (!resource) {
		wl_client_post_no_memory(client);
		return;
	}
	wl_resource_set_implementation(resource, &manager_impl, NULL,
		handle_resource_destroy);
	wl_list_insert(&resources, wl_resource_get_link(resource));
	send_mirrors(resource);
}

static void
handle_display_destroy(struct wl_listener *listener, void *data)
{
	wl_list_remove(&on_display_destroy.link);
	global = NULL;
}

void
output_mirror_init(void)
{
	wl_list_init(&resources);
	global = wl_global_create(server.wl_display,
		&zhenn_output_mirror_manager_v1_interface, MANAGER_VERSION,
		NULL, handle_bind);
	if (!global) {
		wlr_log(WLR_ERROR, "cannot create output-mirror global");
		return;
	}
	on_display_destroy.notify = handle_display_destroy;
	wl_display_add_destroy_listener(server.wl_display, &on_display_destroy);
}
