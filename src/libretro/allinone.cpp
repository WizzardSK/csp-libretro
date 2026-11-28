/*
	Common Source Code Project as one libretro core: every machine of the
	project, picked by the core option Machine (at the next start).

	tools/allinone.sh builds each machine as for its own core and puts its
	name in front of every symbol it defines (<machine>__retro_run, ...), so
	this file sees one set of libretro functions per machine (models.h) and
	forwards to the chosen one. Each machine's core options get the machine's
	name in their key (csp_<machine>_boot_mode) and only the chosen machine's
	are shown.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <algorithm>
#include <ctype.h>

#include "libretro.h"

#define CSP_MODEL(m, name) \
	extern "C" { \
	void m##__retro_set_environment(retro_environment_t); \
	void m##__retro_set_video_refresh(retro_video_refresh_t); \
	void m##__retro_set_audio_sample(retro_audio_sample_t); \
	void m##__retro_set_audio_sample_batch(retro_audio_sample_batch_t); \
	void m##__retro_set_input_poll(retro_input_poll_t); \
	void m##__retro_set_input_state(retro_input_state_t); \
	void m##__retro_init(void); \
	void m##__retro_deinit(void); \
	void m##__retro_get_system_av_info(struct retro_system_av_info *); \
	void m##__retro_set_controller_port_device(unsigned, unsigned); \
	void m##__retro_reset(void); \
	void m##__retro_run(void); \
	size_t m##__retro_serialize_size(void); \
	bool m##__retro_serialize(void *, size_t); \
	bool m##__retro_unserialize(const void *, size_t); \
	bool m##__retro_load_game(const struct retro_game_info *); \
	void m##__retro_unload_game(void); \
	}
#include "models.h"
#undef CSP_MODEL

struct model_t {
	const char *id, *name;
	void (*set_environment)(retro_environment_t);
	void (*set_video_refresh)(retro_video_refresh_t);
	void (*set_audio_sample)(retro_audio_sample_t);
	void (*set_audio_sample_batch)(retro_audio_sample_batch_t);
	void (*set_input_poll)(retro_input_poll_t);
	void (*set_input_state)(retro_input_state_t);
	void (*init)(void);
	void (*deinit)(void);
	void (*get_system_av_info)(struct retro_system_av_info *);
	void (*set_controller_port_device)(unsigned, unsigned);
	void (*reset)(void);
	void (*run)(void);
	size_t (*serialize_size)(void);
	bool (*serialize)(void *, size_t);
	bool (*unserialize)(const void *, size_t);
	bool (*load_game)(const struct retro_game_info *);
	void (*unload_game)(void);
};

#define CSP_MODEL(m, name) { #m, name, \
	m##__retro_set_environment, m##__retro_set_video_refresh, m##__retro_set_audio_sample, \
	m##__retro_set_audio_sample_batch, m##__retro_set_input_poll, m##__retro_set_input_state, \
	m##__retro_init, m##__retro_deinit, m##__retro_get_system_av_info, \
	m##__retro_set_controller_port_device, m##__retro_reset, m##__retro_run, \
	m##__retro_serialize_size, m##__retro_serialize, m##__retro_unserialize, \
	m##__retro_load_game, m##__retro_unload_game },
static const model_t models[] = {
#include "models.h"
};
#undef CSP_MODEL
static const int num_models = sizeof(models) / sizeof(models[0]);

static retro_environment_t frontend_env;
static int cur = -1;		// the machine whose calls go through model_env
static int active = -1;		// the machine running
static bool collecting;

// every machine's options, under keys of their own
struct var_t {
	int model;
	std::string key, desc;
};
static std::vector<var_t> vars;
static std::vector<std::string> machine_labels;	// per model, as the Machine option lists it
// RetroArch takes at most 127 values per option, fewer than the machines:
// the machine is picked in two steps, its maker (the first word of its
// name) and then the machine among that maker's
static std::vector<std::string> makers;		// sorted
static std::vector<int> model_maker;		// per model, index into makers
static std::vector<std::string> maker_keys, maker_descs;
static std::string maker_desc;

static std::string model_key(int m, const char *key)
{
	// csp_boot_mode -> csp_<machine>_boot_mode
	std::string k(key);
	if(k.compare(0, 4, "csp_") == 0) k = k.substr(4);
	return std::string("csp_") + models[m].id + "_" + k;
}

static bool RETRO_CALLCONV model_env(unsigned cmd, void *data)
{
	switch(cmd) {
	case RETRO_ENVIRONMENT_SET_VARIABLES:
		if(collecting && cur >= 0) {
			for(const retro_variable *v = (const retro_variable *)data; v && v->key; v++) {
				var_t n;
				n.model = cur;
				n.key = model_key(cur, v->key);
				n.desc = machine_labels[cur] + ": " + v->value;
				vars.push_back(n);
			}
		}
		return true;
	case RETRO_ENVIRONMENT_GET_VARIABLE: {
		retro_variable *v = (retro_variable *)data;
		if(!v || !v->key || cur < 0) return false;
		std::string k = model_key(cur, v->key);
		retro_variable q = { k.c_str(), NULL };
		bool r = frontend_env(cmd, &q);
		v->value = q.value;
		return r;
	}
	case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_UPDATE_DISPLAY_CALLBACK:
		return false;
	default:
		return frontend_env(cmd, data);
	}
}

static int chosen_maker()
{
	retro_variable v = { "csp_maker", NULL };
	if(frontend_env(RETRO_ENVIRONMENT_GET_VARIABLE, &v) && v.value) {
		for(size_t i = 0; i < makers.size(); i++) {
			if(makers[i] == v.value) return i;
		}
	}
	return 0;
}

static int chosen_model()
{
	int mk = chosen_maker();
	retro_variable v = { maker_keys[mk].c_str(), NULL };
	if(frontend_env(RETRO_ENVIRONMENT_GET_VARIABLE, &v) && v.value) {
		for(int i = 0; i < num_models; i++) {
			if(model_maker[i] == mk && machine_labels[i] == v.value) return i;
		}
	}
	for(int i = 0; i < num_models; i++) {
		if(model_maker[i] == mk) return i;
	}
	return 0;
}

// only the chosen machine's options are shown
static bool RETRO_CALLCONV update_display(void)
{
	static int shown = -2;
	int m = chosen_model();
	if(m == shown) return false;
	shown = m;
	for(size_t i = 0; i < maker_keys.size(); i++) {
		retro_core_option_display d = { maker_keys[i].c_str(), (int)i == model_maker[m] };
		frontend_env(RETRO_ENVIRONMENT_SET_CORE_OPTIONS_DISPLAY, &d);
	}
	for(size_t i = 0; i < vars.size(); i++) {
		retro_core_option_display d = { vars[i].key.c_str(), vars[i].model == m };
		frontend_env(RETRO_ENVIRONMENT_SET_CORE_OPTIONS_DISPLAY, &d);
	}
	return true;
}

void retro_set_environment(retro_environment_t cb)
{
	frontend_env = cb;

	// the machines' names; one shared by two machines gets the project's name too
	machine_labels.clear();
	for(int i = 0; i < num_models; i++) {
		int same = 0;
		for(int j = 0; j < num_models; j++) {
			if(!strcmp(models[i].name, models[j].name)) same++;
		}
		machine_labels.push_back(same > 1 ? std::string(models[i].name) + " (" + models[i].id + ")" : models[i].name);
		std::string &l = machine_labels.back();
		l.erase(std::remove(l.begin(), l.end(), '|'), l.end());
		l.erase(std::remove(l.begin(), l.end(), ';'), l.end());
	}

	// each machine's options
	vars.clear();
	collecting = true;
	for(int i = 0; i < num_models; i++) {
		cur = i;
		models[i].set_environment(model_env);
	}
	collecting = false;
	cur = -1;

	// Manufacturer, then Machine among its machines, sorted by name
	makers.clear();
	model_maker.assign(num_models, 0);
	for(int i = 0; i < num_models; i++) {
		std::string mk = machine_labels[i].substr(0, machine_labels[i].find(' '));
		if(std::find(makers.begin(), makers.end(), mk) == makers.end()) makers.push_back(mk);
	}
	std::sort(makers.begin(), makers.end());
	for(int i = 0; i < num_models; i++) {
		std::string mk = machine_labels[i].substr(0, machine_labels[i].find(' '));
		model_maker[i] = std::find(makers.begin(), makers.end(), mk) - makers.begin();
	}
	maker_desc = "Manufacturer (restart); ";
	maker_keys.clear();
	maker_descs.clear();
	for(size_t k = 0; k < makers.size(); k++) {
		if(k) maker_desc += "|";
		maker_desc += makers[k];
		std::vector<std::string> names;
		for(int i = 0; i < num_models; i++) {
			if(model_maker[i] == (int)k) names.push_back(machine_labels[i]);
		}
		std::sort(names.begin(), names.end());
		std::string key = "csp_machine_";
		for(size_t c = 0; c < makers[k].size(); c++) {
			char ch = makers[k][c];
			key += isalnum((unsigned char)ch) ? (char)tolower((unsigned char)ch) : '_';
		}
		std::string desc = "Machine (restart); ";
		for(size_t n = 0; n < names.size(); n++) {
			if(n) desc += "|";
			desc += names[n];
		}
		maker_keys.push_back(key);
		maker_descs.push_back(desc);
	}
	std::vector<retro_variable> all;
	retro_variable mv = { "csp_maker", maker_desc.c_str() };
	all.push_back(mv);
	for(size_t k = 0; k < makers.size(); k++) {
		retro_variable v = { maker_keys[k].c_str(), maker_descs[k].c_str() };
		all.push_back(v);
	}
	for(size_t i = 0; i < vars.size(); i++) {
		retro_variable v = { vars[i].key.c_str(), vars[i].desc.c_str() };
		all.push_back(v);
	}
	retro_variable end = { NULL, NULL };
	all.push_back(end);
	cb(RETRO_ENVIRONMENT_SET_VARIABLES, &all[0]);

	struct retro_core_options_update_display_callback dc = { update_display };
	cb(RETRO_ENVIRONMENT_SET_CORE_OPTIONS_UPDATE_DISPLAY_CALLBACK, &dc);
	update_display();
}

void retro_set_video_refresh(retro_video_refresh_t cb)
{
	for(int i = 0; i < num_models; i++) models[i].set_video_refresh(cb);
}

void retro_set_audio_sample(retro_audio_sample_t cb)
{
	for(int i = 0; i < num_models; i++) models[i].set_audio_sample(cb);
}

void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb)
{
	for(int i = 0; i < num_models; i++) models[i].set_audio_sample_batch(cb);
}

void retro_set_input_poll(retro_input_poll_t cb)
{
	for(int i = 0; i < num_models; i++) models[i].set_input_poll(cb);
}

void retro_set_input_state(retro_input_state_t cb)
{
	for(int i = 0; i < num_models; i++) models[i].set_input_state(cb);
}

void retro_set_controller_port_device(unsigned port, unsigned device)
{
	if(active >= 0) models[active].set_controller_port_device(port, device);
}

unsigned retro_api_version(void)
{
	return RETRO_API_VERSION;
}

void retro_get_system_info(struct retro_system_info *info)
{
	memset(info, 0, sizeof(*info));
	info->library_name     = "Common Source Code Project";
	info->library_version  = "2026-01-01";
	info->valid_extensions = "m3u|d88|d77|1dd|td0|imd|dsk|nfd|fdi|hdm|2d|img|ima|wav|cas|cmt|mzt|mzf|tap|t77|rom|bin|ram|hex|thd|nhd|hdi|hdd|ccd|cue|b77|bbl";
	info->need_fullpath    = true;
	info->block_extract    = false;
}

void retro_get_system_av_info(struct retro_system_av_info *info)
{
	if(active >= 0) {
		models[active].get_system_av_info(info);
		return;
	}
	memset(info, 0, sizeof(*info));
	info->geometry.base_width = info->geometry.max_width = 640;
	info->geometry.base_height = info->geometry.max_height = 400;
	info->geometry.aspect_ratio = 4.0f / 3.0f;
	info->timing.fps = 60.0;
	info->timing.sample_rate = 44100.0;
}

void retro_init(void)
{
}

void retro_deinit(void)
{
}

bool retro_load_game(const struct retro_game_info *game)
{
	int m = chosen_model();
	cur = m;
	models[m].init();
	if(!models[m].load_game(game)) {
		models[m].deinit();
		cur = -1;
		return false;
	}
	active = m;
	return true;
}

void retro_unload_game(void)
{
	if(active >= 0) {
		models[active].unload_game();
		models[active].deinit();
	}
	active = cur = -1;
}

void retro_reset(void)
{
	if(active >= 0) models[active].reset();
}

void retro_run(void)
{
	if(active >= 0) models[active].run();
}

size_t retro_serialize_size(void)
{
	return active >= 0 ? models[active].serialize_size() : 0;
}

bool retro_serialize(void *data, size_t size)
{
	return active >= 0 && models[active].serialize(data, size);
}

bool retro_unserialize(const void *data, size_t size)
{
	return active >= 0 && models[active].unserialize(data, size);
}

void retro_cheat_reset(void)
{
}

void retro_cheat_set(unsigned index, bool enabled, const char *code)
{
}

bool retro_load_game_special(unsigned type, const struct retro_game_info *info, size_t num)
{
	return false;
}

unsigned retro_get_region(void)
{
	return RETRO_REGION_NTSC;
}

void *retro_get_memory_data(unsigned id)
{
	return NULL;
}

size_t retro_get_memory_size(unsigned id)
{
	return 0;
}
