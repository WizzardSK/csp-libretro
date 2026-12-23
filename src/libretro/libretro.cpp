/*
	Common Source Code Project as a libretro core

	One core per machine, as the project builds one emulator per machine:
	the machine's define (_SMC777, ...) picks the VM at compile time. The EMU
	runs one frame per retro_run; the VM's ROMs are read from
	system/csp/<config name>/ (smc777/, ...).
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <string>
#include <vector>
#include <algorithm>

#include "../emu.h"
#include "../fileio.h"
#include "libretro.h"

#ifdef _WIN32
#define PATH_SEP "\\"
#else
#define PATH_SEP "/"
#endif

// the directory create_local_path() and get_application_path() use
_TCHAR libretro_app_path[_MAX_PATH] = _T("./");
// the sound format the EMU sets the VM up with: one frame's samples
int libretro_sound_rate = 44100;
int libretro_sound_samples = 735;

static retro_environment_t        environ_cb;
static retro_video_refresh_t      video_cb;
static retro_audio_sample_batch_t audio_batch_cb;
static retro_input_poll_t         input_poll_cb;
static retro_input_state_t        input_state_cb;
static retro_log_printf_t         log_cb;

static EMU* emu = NULL;
static char system_dir[_MAX_PATH];
static char save_dir[_MAX_PATH];
static char content_path[_MAX_PATH];

static void log_msg(enum retro_log_level level, const char *fmt, ...)
{
	char buf[1024];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	if(log_cb) log_cb(level, "[CSP] %s", buf);
	else fprintf(stderr, "[CSP] %s", buf);
}

static void mkdir_p(const char *path)
{
	char tmp[_MAX_PATH];
	snprintf(tmp, sizeof(tmp), "%s", path);
	for(char *p = tmp + 1; *p; p++) {
		if(*p == '/' || *p == '\\') {
			char c = *p;
			*p = 0;
#ifdef _WIN32
			mkdir(tmp);
#else
			mkdir(tmp, 0755);
#endif
			*p = c;
		}
	}
#ifdef _WIN32
	mkdir(tmp);
#else
	mkdir(tmp, 0755);
#endif
}

// ----------------------------------------------------------------------------
// keyboard: libretro keys to the Windows virtual key codes the VMs read
// ----------------------------------------------------------------------------

static int vk_of(unsigned k)
{
	if(k >= RETROK_a && k <= RETROK_z) return 0x41 + (k - RETROK_a);
	if(k >= RETROK_0 && k <= RETROK_9) return 0x30 + (k - RETROK_0);
	if(k >= RETROK_F1 && k <= RETROK_F15) return 0x70 + (k - RETROK_F1);
	if(k >= RETROK_KP0 && k <= RETROK_KP9) return 0x60 + (k - RETROK_KP0);
	switch(k) {
	case RETROK_BACKSPACE:    return 0x08;
	case RETROK_TAB:          return 0x09;
	case RETROK_CLEAR:        return 0x0c;
	case RETROK_RETURN:       return 0x0d;
	case RETROK_KP_ENTER:     return 0x0d;
	case RETROK_PAUSE:        return 0x13;
	case RETROK_CAPSLOCK:     return 0xf0;	// held for a few frames, as win32 does
	case RETROK_ESCAPE:       return 0x1b;
	case RETROK_SPACE:        return 0x20;
	case RETROK_PAGEUP:       return 0x21;
	case RETROK_PAGEDOWN:     return 0x22;
	case RETROK_END:          return 0x23;
	case RETROK_HOME:         return 0x24;
	case RETROK_LEFT:         return 0x25;
	case RETROK_UP:           return 0x26;
	case RETROK_RIGHT:        return 0x27;
	case RETROK_DOWN:         return 0x28;
	case RETROK_INSERT:       return 0x2d;
	case RETROK_DELETE:       return 0x2e;
	case RETROK_KP_MULTIPLY:  return 0x6a;
	case RETROK_KP_PLUS:      return 0x6b;
	case RETROK_KP_MINUS:     return 0x6d;
	case RETROK_KP_PERIOD:    return 0x6e;
	case RETROK_KP_DIVIDE:    return 0x6f;
	case RETROK_LSHIFT:       return 0xa0;
	case RETROK_RSHIFT:       return 0xa1;
	case RETROK_LCTRL:        return 0xa2;
	case RETROK_RCTRL:        return 0xa3;
	case RETROK_LALT:         return 0xa4;
	case RETROK_RALT:         return 0xa5;
	case RETROK_SEMICOLON:    return 0xba;
	case RETROK_EQUALS:       return 0xbb;
	case RETROK_COMMA:        return 0xbc;
	case RETROK_MINUS:        return 0xbd;
	case RETROK_PERIOD:       return 0xbe;
	case RETROK_SLASH:        return 0xbf;
	case RETROK_BACKQUOTE:    return 0xc0;
	case RETROK_LEFTBRACKET:  return 0xdb;
	case RETROK_BACKSLASH:    return 0xdc;
	case RETROK_RIGHTBRACKET: return 0xdd;
	case RETROK_QUOTE:        return 0xde;
	default: return -1;
	}
}

#define KEYQ 256
static int keyq[KEYQ];
static int keyq_head, keyq_tail;

static void RETRO_CALLCONV keyboard_cb(bool down, unsigned keycode, uint32_t character, uint16_t mod)
{
	int vk = vk_of(keycode);
	if(vk < 0) return;
	if(((keyq_tail + 1) % KEYQ) == keyq_head) return;
	keyq[keyq_tail] = vk | (down ? 0x1000 : 0);
	keyq_tail = (keyq_tail + 1) % KEYQ;
}

static void handle_input()
{
	OSD* osd = emu->get_osd();
	while(keyq_head != keyq_tail) {
		int e = keyq[keyq_head];
		keyq_head = (keyq_head + 1) % KEYQ;
		if(e & 0x1000) {
			emu->key_down(e & 0xff, false, false);
		} else if((e & 0xff) != 0xf0) {
			emu->key_up(e & 0xff, false);
		}
	}
	// RetroPad: bit 0 up, 1 down, 2 left, 3 right, 4.. buttons (A, B, X, Y, L, R, Select, Start)
	static const unsigned buttons[] = {
		RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B, RETRO_DEVICE_ID_JOYPAD_X, RETRO_DEVICE_ID_JOYPAD_Y,
		RETRO_DEVICE_ID_JOYPAD_L, RETRO_DEVICE_ID_JOYPAD_R, RETRO_DEVICE_ID_JOYPAD_SELECT, RETRO_DEVICE_ID_JOYPAD_START,
	};
	for(int port = 0; port < 2; port++) {
		uint32_t s = 0;
		if(input_state_cb(port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_UP))    s |= 0x01;
		if(input_state_cb(port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_DOWN))  s |= 0x02;
		if(input_state_cb(port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_LEFT))  s |= 0x04;
		if(input_state_cb(port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_RIGHT)) s |= 0x08;
		for(int i = 0; i < 8; i++) {
			if(input_state_cb(port, RETRO_DEVICE_JOYPAD, 0, buttons[i])) s |= 0x10 << i;
		}
		osd->set_joy_status(port, s);
	}
	int dx = input_state_cb(0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_X);
	int dy = input_state_cb(0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_Y);
	int mb = (input_state_cb(0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_LEFT) ? 1 : 0) |
	         (input_state_cb(0, RETRO_DEVICE_MOUSE, 0, RETRO_DEVICE_ID_MOUSE_RIGHT) ? 2 : 0);
	osd->set_mouse_status(dx, dy, mb);
}

// ----------------------------------------------------------------------------
// tape autostart: what one types on the machine to load and start a tape
// (core option Tape Autostart), typed through the VM's auto key once the
// machine has reached its prompt
// ----------------------------------------------------------------------------

#if defined(USE_TAPE) && defined(USE_AUTO_KEY)
#if defined(_MZ700) || defined(_MZ1500)
#define TAPE_COMMAND "L\r"			// monitor 1Z-013A / 9Z-502M: load and run
#define TAPE_COMMAND_FRAME 60
#elif defined(_FM8) || defined(_FM7) || defined(_FMNEW7) || defined(_FM77_VARIANTS) || defined(_FM77AV_VARIANTS)
#define TAPE_COMMAND "RUN\"\"\r"		// F-BASIC: load the first program and run it
#define TAPE_COMMAND_FRAME 180
#endif
#endif
static bool tape_loaded;
static bool have_autotype;		// <content>.autotype is typed instead (below)
#ifdef TAPE_COMMAND
static bool tape_autostart = true;
static int tape_frames;

static void update_tape_autostart()
{
	if(!tape_loaded || !tape_autostart || tape_frames > TAPE_COMMAND_FRAME || have_autotype) return;
	if(++tape_frames == TAPE_COMMAND_FRAME) {
		char cmd[] = TAPE_COMMAND;
		emu->set_auto_key_list(cmd, (int)strlen(cmd));
		emu->start_auto_key();
	}
}
#endif

// ----------------------------------------------------------------------------
// typed content: a text file <content>.autotype next to the content is typed
// on the machine's keyboard, each line followed by Return. A line "@N" makes
// the next text wait until frame N (the first waits until frame 180). Used
// for disks and tapes that wait at a BASIC prompt; it replaces Tape Autostart.
// A line "!play" presses the tape's Play at that point instead of typing: a
// machine without motor control (Family BASIC) reads the tape only while the
// user has Play pressed, after typing LOAD. A line "!wait" waits until the
// tape has stopped (played through, or stopped by the machine) and types what
// follows a second later at the earliest: RUN after a load whose length
// depends on how fast the machine is emulated. A line "!key N" presses the
// key of Windows virtual key code N (decimal) for a few frames: "!key 20" is
// Caps Lock, for machines whose typing assumes it on (Multi 8).
// ----------------------------------------------------------------------------

#ifdef USE_AUTO_KEY
struct autotype_step_t { int frame; std::string text; bool play, wait; int key; };
static int autotype_key, autotype_key_up;	// a key held down by !key, released at frame
static std::vector<autotype_step_t> autotype_steps;
static size_t autotype_next;
static int autotype_frames;

static void read_autotype(const char *content)
{
	autotype_steps.clear();
	autotype_next = 0;
	autotype_key = 0;
	autotype_frames = 0;
	have_autotype = false;
	std::string path = std::string(content) + ".autotype";
	FILE *f = csp_fopen(path.c_str(), "rb");
	if(!f) return;
	int frame = 180;
	char line[1024];
	while(fgets(line, sizeof(line), f)) {
		size_t n = strlen(line);
		while(n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
		if(line[0] == '@') {
			frame = atoi(line + 1);
			continue;
		}
		autotype_step_t st = { frame, std::string(line) + "\r", false, false, 0 };
		if(!strcmp(line, "!play")) {
			st.text.clear();
			st.play = true;
		} else if(!strcmp(line, "!wait")) {
			st.text.clear();
			st.wait = true;
		} else if(!strncmp(line, "!key ", 5)) {
			st.text.clear();
			st.key = atoi(line + 5);
		}
		autotype_steps.push_back(st);
	}
	fclose(f);
	have_autotype = !autotype_steps.empty();
	log_msg(RETRO_LOG_INFO, "typing %u lines from %s\n", (unsigned)autotype_steps.size(), path.c_str());
}

static void update_autotype()
{
	if(autotype_key) {
		if(++autotype_frames >= autotype_key_up) {
			emu->key_up(autotype_key, false);
			autotype_key = 0;
		}
		return;
	}
	if(autotype_next >= autotype_steps.size()) return;
	autotype_frames++;
	if(autotype_frames >= autotype_steps[autotype_next].frame && !emu->is_auto_key_running()) {
		autotype_step_t &st = autotype_steps[autotype_next];
		if(st.wait) {
#ifdef USE_TAPE
			if(emu->is_tape_playing(0)) return;
#endif
			autotype_next++;
			for(size_t i = autotype_next; i < autotype_steps.size(); i++) {
				autotype_steps[i].frame = std::max(autotype_steps[i].frame, autotype_frames + 60);
			}
			return;
		}
		autotype_next++;
		if(st.key) {
			autotype_key = st.key;
			autotype_key_up = autotype_frames + 10;
			emu->key_down(autotype_key, false, false);
			return;
		}
		if(st.play) {
#ifdef USE_TAPE
			emu->push_play(0);
#endif
			return;
		}
		std::string &t = st.text;
		std::vector<char> buf(t.begin(), t.end());
		emu->set_auto_key_list(&buf[0], (int)buf.size());
		emu->start_auto_key();
	}
}
#endif

// ----------------------------------------------------------------------------
// content: the medium is picked by the file's extension, as winmain.cpp does
// ----------------------------------------------------------------------------

static bool ext_is(const char *path, const char *const *exts)
{
	for(int i = 0; exts[i]; i++) {
		if(check_file_extension(path, exts[i])) return true;
	}
	return false;
}

static bool open_content(const char *path)
{
#if defined(USE_CART)
	static const char *const cart[] = { ".rom", ".bin", ".hex", ".sc", ".sg", ".gg", ".col", ".sms", ".60", ".pce", NULL };
	if(ext_is(path, cart)) { emu->open_cart(0, path); return true; }
#endif
#if defined(USE_FLOPPY_DISK)
	static const char *const fd[] = { ".d88", ".d8e", ".d77", ".1dd", ".td0", ".imd", ".dsk", ".nfd", ".fdi", ".hdm", ".hd5",
		".hd4", ".hdb", ".dd9", ".dd6", ".tfd", ".xdf", ".2d", ".sf7", ".img", ".ima", ".vfd", NULL };
	if(ext_is(path, fd)) {
		emu->open_floppy_disk(0, path, 0);
#if USE_FLOPPY_DISK >= 2
		if(emu->d88_file[0].bank_num > 1) {
			emu->open_floppy_disk(1, path, 1);
		}
#endif
		return true;
	}
#endif
#if defined(USE_HARD_DISK)
	static const char *const hd[] = { ".thd", ".nhd", ".hdi", ".hdd", NULL };
	if(ext_is(path, hd)) { emu->open_hard_disk(0, path); return true; }
#endif
#if defined(USE_TAPE)
	static const char *const tape[] = { ".wav", ".cas", ".p6", ".p6t", ".cmt", ".n80", ".t88", ".mzt", ".mzf", ".m12", ".mti",
		".mtw", ".tap", ".t77", NULL };
	if(ext_is(path, tape)) { emu->play_tape(0, path); tape_loaded = true; return true; }
#endif
#if defined(USE_COMPACT_DISC)
	static const char *const cd[] = { ".ccd", ".cue", NULL };
	if(ext_is(path, cd)) { emu->open_compact_disc(0, path); return true; }
#endif
#if defined(USE_BINARY_FILE)
	static const char *const bin[] = { ".ram", ".bin", ".hex", NULL };
	if(ext_is(path, bin)) { emu->load_binary(0, path); return true; }
#endif
#if defined(USE_BUBBLE)
	static const char *const bbl[] = { ".b77", ".bbl", NULL };
	if(ext_is(path, bbl)) { emu->open_bubble_casette(0, path, 0); return true; }
#endif
	return false;
}


// ----------------------------------------------------------------------------
// core options: the machine's menu (boot mode, CPU, device and sound types,
// DIP and option switches), generated from its .rc file by Makefile.libretro
// ----------------------------------------------------------------------------

#include <string>
#include <vector>

struct menu_item_t {
	const char *kind;
	int value;
	const char *label;
};
static const menu_item_t menu_items[] = {
#include "menu_options.h"
	{ NULL, 0, NULL }
};

// the config field behind a list kind, NULL when the machine has none
static int* config_field(const char *kind)
{
#ifdef USE_BOOT_MODE
	if(!strcmp(kind, "BOOT_MODE")) return &config.boot_mode;
#endif
#ifdef USE_CPU_TYPE
	if(!strcmp(kind, "CPU_TYPE")) return &config.cpu_type;
#endif
#ifdef USE_DEVICE_TYPE
	if(!strcmp(kind, "DEVICE_TYPE")) return &config.device_type;
#endif
#ifdef USE_DRIVE_TYPE
	if(!strcmp(kind, "DRIVE_TYPE")) return &config.drive_type;
#endif
#ifdef USE_KEYBOARD_TYPE
	if(!strcmp(kind, "KEYBOARD_TYPE")) return &config.keyboard_type;
#endif
#ifdef USE_MOUSE_TYPE
	if(!strcmp(kind, "MOUSE_TYPE")) return &config.mouse_type;
#endif
#ifdef USE_JOYSTICK_TYPE
	if(!strcmp(kind, "JOYSTICK_TYPE")) return &config.joystick_type;
#endif
#ifdef USE_SOUND_TYPE
	if(!strcmp(kind, "SOUND_TYPE")) return &config.sound_type;
#endif
#ifdef USE_MONITOR_TYPE
	if(!strcmp(kind, "MONITOR_TYPE")) return &config.monitor_type;
#endif
#ifdef USE_PRINTER_TYPE
	if(!strcmp(kind, "PRINTER_TYPE")) return &config.printer_type;
#endif
#ifdef USE_SERIAL_TYPE
	if(!strcmp(kind, "SERIAL_TYPE")) return &config.serial_type;
#endif
	return NULL;
}

// the bit field behind a switch kind
static uint32_t* switch_field(const char *kind)
{
#ifdef USE_DIPSWITCH
	if(!strcmp(kind, "DIPSWITCH")) return (uint32_t*)&config.dipswitch;
#endif
#ifdef USE_OPTION_SWITCH
	if(!strcmp(kind, "OPTION_SWITCH")) return (uint32_t*)&config.option_switch;
#endif
	return NULL;
}

static const char* kind_title(const char *kind)
{
	static const char *const t[][2] = {
		{ "BOOT_MODE", "Boot Mode" }, { "CPU_TYPE", "CPU" }, { "DEVICE_TYPE", "Device" },
		{ "DRIVE_TYPE", "Drive" }, { "KEYBOARD_TYPE", "Keyboard" }, { "MOUSE_TYPE", "Mouse" },
		{ "JOYSTICK_TYPE", "Joystick" }, { "SOUND_TYPE", "Sound" }, { "MONITOR_TYPE", "Display" },
		{ "PRINTER_TYPE", "Printer" }, { "SERIAL_TYPE", "Serial" },
	};
	for(size_t i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
		if(!strcmp(kind, t[i][0])) return t[i][1];
	}
	return kind;
}

static std::string clean_label(const char *l)
{
	std::string r;
	for(; *l; l++) {
		if(*l == '&' || *l == '|' || *l == ';') continue;
		if(*l == '\\' && l[1] == 't') break;
		r += *l;
	}
	return r;
}

struct core_option_t {
	std::string key, desc;
	const char *kind;
	int bit;			// switches: the bit, lists: -1
	std::vector<std::pair<std::string, int> > values;	// label, value
};
static std::vector<core_option_t> core_options;

static void build_core_options()
{
	core_options.clear();
	for(const menu_item_t *m = menu_items; m->kind; m++) {
		if(config_field(m->kind)) {
			core_option_t *o = NULL;
			for(size_t i = 0; i < core_options.size(); i++) {
				if(core_options[i].kind == m->kind || !strcmp(core_options[i].kind, m->kind)) o = &core_options[i];
			}
			if(!o) {
				core_option_t n;
				n.kind = m->kind;
				n.bit = -1;
				n.key = std::string("csp_") + m->kind;
				for(size_t i = 0; i < n.key.size(); i++) n.key[i] = tolower(n.key[i]);
				core_options.push_back(n);
				o = &core_options.back();
			}
			bool seen = false;
			for(size_t j = 0; j < o->values.size(); j++) {
				if(o->values[j].second == m->value) seen = true;
			}
			if(!seen) o->values.push_back(std::make_pair(clean_label(m->label), m->value));
		} else if(switch_field(m->kind)) {
			bool seen = false;
			for(size_t i = 0; i < core_options.size(); i++) {
				if(core_options[i].bit == m->value && !strcmp(core_options[i].kind, m->kind)) seen = true;
			}
			if(seen) continue;
			core_option_t n;
			n.kind = m->kind;
			n.bit = m->value;
			char key[64];
			snprintf(key, sizeof(key), "csp_%s_%d", !strcmp(m->kind, "DIPSWITCH") ? "dipswitch" : "option_switch", m->value);
			n.key = key;
			n.values.push_back(std::make_pair(clean_label(m->label), 1));
			core_options.push_back(n);
		}
	}
	// descriptions with the machine's default first
	for(size_t i = 0; i < core_options.size(); i++) {
		core_option_t &o = core_options[i];
		if(o.bit < 0) {
			int def = *config_field(o.kind);
			o.desc = std::string(kind_title(o.kind)) + " (restart); ";
			std::string rest;
			for(size_t j = 0; j < o.values.size(); j++) {
				if(o.values[j].second == def) o.desc += o.values[j].first;
			}
			for(size_t j = 0; j < o.values.size(); j++) {
				if(o.values[j].second != def) rest += "|" + o.values[j].first;
			}
			if(o.desc.size() && o.desc[o.desc.size() - 1] == ' ') {
				rest = rest.size() ? rest.substr(1) : rest;
			}
			o.desc += rest;
		} else {
			bool on = (*switch_field(o.kind) >> o.bit) & 1;
			o.desc = o.values[0].first + " (restart); " + (on ? "enabled|disabled" : "disabled|enabled");
		}
	}
}

static void set_core_options()
{
	std::vector<retro_variable> vars;
	for(size_t i = 0; i < core_options.size(); i++) {
		retro_variable v = { core_options[i].key.c_str(), core_options[i].desc.c_str() };
		vars.push_back(v);
	}
#ifdef TAPE_COMMAND
	retro_variable ta = { "csp_tape_autostart", "Tape Autostart (restart); enabled|disabled" };
	vars.push_back(ta);
#endif
	retro_variable end = { NULL, NULL };
	vars.push_back(end);
	environ_cb(RETRO_ENVIRONMENT_SET_VARIABLES, &vars[0]);
}

// reads the options into config; true when one changed
static bool apply_core_options()
{
	bool changed = false;
	for(size_t i = 0; i < core_options.size(); i++) {
		core_option_t &o = core_options[i];
		retro_variable v = { o.key.c_str(), NULL };
		if(!environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &v) || !v.value) continue;
		if(o.bit < 0) {
			for(size_t j = 0; j < o.values.size(); j++) {
				if(o.values[j].first == v.value && *config_field(o.kind) != o.values[j].second) {
					*config_field(o.kind) = o.values[j].second;
					changed = true;
				}
			}
		} else {
			uint32_t *f = switch_field(o.kind);
			uint32_t bit = 1u << o.bit;
			uint32_t nv = !strcmp(v.value, "enabled") ? (*f | bit) : (*f & ~bit);
			if(nv != *f) {
				*f = nv;
				changed = true;
			}
		}
	}
#ifdef TAPE_COMMAND
	retro_variable ta = { "csp_tape_autostart", NULL };
	if(environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE, &ta) && ta.value) {
		tape_autostart = strcmp(ta.value, "disabled") != 0;
	}
#endif
	return changed;
}


// ----------------------------------------------------------------------------
// disk control: the floppies of an .m3u (or the one content floppy), swapped
// in the first drive from RetroArch's Disc Control menu
// ----------------------------------------------------------------------------

#ifdef USE_FLOPPY_DISK
static std::vector<std::string> disk_images;
static unsigned disk_index;
static bool disk_ejected;

static bool is_floppy(const char *path)
{
	static const char *const fd[] = { ".d88", ".d8e", ".d77", ".1dd", ".td0", ".imd", ".dsk", ".nfd", ".fdi", ".hdm",
		".hd5", ".hd4", ".hdb", ".dd9", ".dd6", ".tfd", ".xdf", ".2d", ".sf7", ".img", ".ima", ".vfd", NULL };
	for(int i = 0; fd[i]; i++) {
		if(check_file_extension(path, fd[i])) return true;
	}
	return false;
}

static void read_m3u(const char *path)
{
	disk_images.clear();
	FILE *f = csp_fopen(path, "r");
	if(!f) return;
	std::string dir(path);
	size_t sl = dir.find_last_of("/\\");
	dir = (sl == std::string::npos) ? "" : dir.substr(0, sl + 1);
	char line[_MAX_PATH];
	while(fgets(line, sizeof(line), f)) {
		std::string l(line);
		while(!l.empty() && (l[l.size() - 1] == '\n' || l[l.size() - 1] == '\r' || l[l.size() - 1] == ' ')) l.erase(l.size() - 1);
		if(l.empty() || l[0] == '#') continue;
		bool abs = l[0] == '/' || l[0] == '\\' || (l.size() > 1 && l[1] == ':');
		disk_images.push_back(abs ? l : dir + l);
	}
	fclose(f);
}

static bool RETRO_CALLCONV set_eject_state(bool ejected)
{
	if(!emu || ejected == disk_ejected) return true;
	if(ejected) {
		emu->close_floppy_disk(0);
	} else if(disk_index < disk_images.size()) {
		emu->open_floppy_disk(0, disk_images[disk_index].c_str(), 0);
	}
	disk_ejected = ejected;
	return true;
}

static bool RETRO_CALLCONV get_eject_state(void)
{
	return disk_ejected;
}

static unsigned RETRO_CALLCONV get_image_index(void)
{
	return disk_index;
}

static bool RETRO_CALLCONV set_image_index(unsigned index)
{
	if(!disk_ejected) return false;
	disk_index = index;
	return true;
}

static unsigned RETRO_CALLCONV get_num_images(void)
{
	return disk_images.size();
}

static bool RETRO_CALLCONV replace_image_index(unsigned index, const struct retro_game_info *info)
{
	if(index >= disk_images.size()) return false;
	if(!info || !info->path) {
		disk_images.erase(disk_images.begin() + index);
		if(disk_index >= disk_images.size() && disk_index > 0) disk_index--;
	} else {
		disk_images[index] = info->path;
	}
	return true;
}

static bool RETRO_CALLCONV add_image_index(void)
{
	disk_images.push_back("");
	return true;
}

static bool RETRO_CALLCONV set_initial_image(unsigned index, const char *path)
{
	return false;
}

static bool RETRO_CALLCONV get_image_path(unsigned index, char *path, size_t len)
{
	if(index >= disk_images.size() || disk_images[index].empty()) return false;
	snprintf(path, len, "%s", disk_images[index].c_str());
	return true;
}

static bool RETRO_CALLCONV get_image_label(unsigned index, char *label, size_t len)
{
	if(index >= disk_images.size() || disk_images[index].empty()) return false;
	const std::string &p = disk_images[index];
	size_t sl = p.find_last_of("/\\");
	snprintf(label, len, "%s", (sl == std::string::npos ? p : p.substr(sl + 1)).c_str());
	return true;
}

static void set_disk_control()
{
	static struct retro_disk_control_ext_callback ext = {
		set_eject_state, get_eject_state, get_image_index, set_image_index, get_num_images,
		replace_image_index, add_image_index, set_initial_image, get_image_path, get_image_label,
	};
	static struct retro_disk_control_callback basic = {
		set_eject_state, get_eject_state, get_image_index, set_image_index, get_num_images,
		replace_image_index, add_image_index,
	};
	unsigned version = 0;
	if(environ_cb(RETRO_ENVIRONMENT_GET_DISK_CONTROL_INTERFACE_VERSION, &version) && version >= 1) {
		environ_cb(RETRO_ENVIRONMENT_SET_DISK_CONTROL_EXT_INTERFACE, &ext);
	} else {
		environ_cb(RETRO_ENVIRONMENT_SET_DISK_CONTROL_INTERFACE, &basic);
	}
}
#endif

// ----------------------------------------------------------------------------
// libretro API
// ----------------------------------------------------------------------------

void csp_vfs_init(retro_environment_t environ_cb);

void retro_set_environment(retro_environment_t cb)
{
	bool no_game = true;
	struct retro_log_callback logging;
	environ_cb = cb;
	if(cb(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &logging)) log_cb = logging.log;
	cb(RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME, &no_game);
	// content at a path only RetroArch opens (Android's saf://) is read
	// through its VFS (vfs_file.cpp)
	csp_vfs_init(cb);

	// the machine's defaults, as initialize_config() sets them
	initialize_config();
	build_core_options();
	set_core_options();
}

void retro_set_video_refresh(retro_video_refresh_t cb)           { video_cb = cb; }
void retro_set_audio_sample(retro_audio_sample_t cb)             { }
void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb) { audio_batch_cb = cb; }
void retro_set_input_poll(retro_input_poll_t cb)                 { input_poll_cb = cb; }
void retro_set_input_state(retro_input_state_t cb)               { input_state_cb = cb; }
void retro_set_controller_port_device(unsigned port, unsigned device) { }

unsigned retro_api_version(void) { return RETRO_API_VERSION; }

void retro_get_system_info(struct retro_system_info *info)
{
	memset(info, 0, sizeof(*info));
	info->library_name     = "CSP " DEVICE_NAME;
	info->library_version  = "2026-01-01";
	info->valid_extensions = "m3u|d88|d77|1dd|td0|imd|dsk|nfd|fdi|hdm|2d|img|ima|wav|cas|cmt|mzt|mzf|tap|t77|rom|bin|ram|hex|thd|nhd|hdi|hdd|ccd|cue|b77|bbl";
	info->need_fullpath    = true;
	info->block_extract    = false;
}

static double frame_rate()
{
	return emu ? emu->get_frame_rate() : FRAMES_PER_SEC;
}

void retro_get_system_av_info(struct retro_system_av_info *info)
{
	int w = SCREEN_WIDTH, h = SCREEN_HEIGHT;
	int aw = SCREEN_WIDTH, ah = SCREEN_HEIGHT;
#ifdef WINDOW_WIDTH_ASPECT
	aw = WINDOW_WIDTH_ASPECT;
#endif
#ifdef WINDOW_HEIGHT_ASPECT
	ah = WINDOW_HEIGHT_ASPECT;
#endif
	if(emu) {
		w = emu->get_osd()->get_vm_screen_width();
		h = emu->get_osd()->get_vm_screen_height();
		aw = emu->get_osd()->get_vm_window_width_aspect();
		ah = emu->get_osd()->get_vm_window_height_aspect();
	}
	info->geometry.base_width   = w;
	info->geometry.base_height  = h;
	info->geometry.max_width    = w > 1024 ? w : 1024;
	info->geometry.max_height   = h > 800 ? h : 800;
	info->geometry.aspect_ratio = (float)aw / (float)ah;
	info->timing.fps            = frame_rate();
	info->timing.sample_rate    = libretro_sound_rate;
}

void retro_init(void)
{
	const char *dir = NULL;
	struct retro_keyboard_callback kb = { keyboard_cb };
	enum retro_pixel_format fmt = RETRO_PIXEL_FORMAT_XRGB8888;

	if(environ_cb(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, &dir) && dir) snprintf(system_dir, sizeof(system_dir), "%s", dir);
	else snprintf(system_dir, sizeof(system_dir), ".");
	dir = NULL;
	if(environ_cb(RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY, &dir) && dir) snprintf(save_dir, sizeof(save_dir), "%s", dir);
	else snprintf(save_dir, sizeof(save_dir), "%s", system_dir);

	// the ROMs: system/csp/<machine>/
	snprintf(libretro_app_path, _MAX_PATH, "%s" PATH_SEP "csp" PATH_SEP "%s" PATH_SEP, system_dir, CONFIG_NAME);
	mkdir_p(libretro_app_path);

	environ_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &fmt);
	environ_cb(RETRO_ENVIRONMENT_SET_KEYBOARD_CALLBACK, &kb);

	// one frame of sound per create_sound(): the VM's rate is a whole number of
	// samples per frame, so one EMU::run() drives one frame
	libretro_sound_samples = (int)(44100.0 / FRAMES_PER_SEC + 0.5);
	libretro_sound_rate = (int)(libretro_sound_samples * FRAMES_PER_SEC + 0.5);
}

void retro_deinit(void)
{
}

bool retro_load_game(const struct retro_game_info *game)
{
	initialize_config();
	config.sound_strict_rendering = false;
	apply_core_options();

	emu = new EMU();
	emu->reset();
	tape_loaded = false;
#ifdef TAPE_COMMAND
	tape_frames = 0;
#endif

	content_path[0] = 0;
	if(game && game->path && game->path[0]) {
		snprintf(content_path, sizeof(content_path), "%s", game->path);
#ifdef USE_FLOPPY_DISK
		disk_images.clear();
		disk_index = 0;
		disk_ejected = false;
		if(check_file_extension(content_path, ".m3u")) {
			// the list's first disk in drive 1, its second in drive 2 when the
			// machine has one (games that ask for disk B there)
			read_m3u(content_path);
			if(disk_images.empty()) {
				log_msg(RETRO_LOG_ERROR, "%s lists no disk\n", content_path);
				return false;
			}
			emu->open_floppy_disk(0, disk_images[0].c_str(), 0);
#if USE_FLOPPY_DISK >= 2
			if(disk_images.size() > 1) {
				emu->open_floppy_disk(1, disk_images[1].c_str(), 0);
			}
#endif
		} else {
			if(is_floppy(content_path)) {
				disk_images.push_back(content_path);
			}
			if(!open_content(content_path)) {
				log_msg(RETRO_LOG_WARN, "no medium of this machine takes %s\n", content_path);
			}
		}
		set_disk_control();
#else
		if(!open_content(content_path)) {
			log_msg(RETRO_LOG_WARN, "no medium of this machine takes %s\n", content_path);
		}
#endif
	}
#ifdef USE_AUTO_KEY
	if(content_path[0]) read_autotype(content_path);
	else { autotype_steps.clear(); have_autotype = false; }
#endif
	log_msg(RETRO_LOG_INFO, "%s, ROMs from %s, %d Hz, %d samples per frame\n", DEVICE_NAME, libretro_app_path,
	        libretro_sound_rate, libretro_sound_samples);
	return true;
}

void retro_unload_game(void)
{
	if(emu) {
		delete emu;
		emu = NULL;
	}
}

void retro_reset(void)
{
	if(emu) emu->reset();
}

void retro_run(void)
{
	bool updated = false;
	if(environ_cb(RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE, &updated) && updated) {
		// the VM takes them on its next reset, as the Windows menu does
		if(apply_core_options()) {
			emu->update_config();
		}
	}
	input_poll_cb();
	handle_input();

#ifdef TAPE_COMMAND
	update_tape_autostart();
#endif
#ifdef USE_AUTO_KEY
	update_autotype();
#endif
	emu->run();
	emu->draw_screen();

	OSD* osd = emu->get_osd();
	int w = osd->get_vm_screen_width(), h = osd->get_vm_screen_height();
	if(osd->get_vm_screen_pixels()) {
		video_cb(osd->get_vm_screen_pixels(), w, h, w * sizeof(scrntype_t));
	}

	int n = 0;
	const int16_t* s = osd->get_sound_out(&n);
	if(n > 0) {
		audio_batch_cb(s, n);
	}
}

// ----------------------------------------------------------------------------
// savestates: the project's own state file (EMU::save_state), passed through a
// file in the save directory, behind a 4-byte length
// ----------------------------------------------------------------------------

#ifdef USE_STATE
static void state_path(char *out, size_t n)
{
	snprintf(out, n, "%s" PATH_SEP "csp_%s.tmp.sta", save_dir, CONFIG_NAME);
}

static long state_to_file()
{
	char p[_MAX_PATH];
	state_path(p, sizeof(p));
	emu->save_state(p);
	FILE *f = fopen(p, "rb");
	if(!f) return -1;
	fseek(f, 0, SEEK_END);
	long n = ftell(f);
	fclose(f);
	return n;
}
#endif

size_t retro_serialize_size(void)
{
#ifdef USE_STATE
	if(!emu) return 0;
	long n = state_to_file();
	// room for media that grow (a disk written to) between the size and the save
	return n > 0 ? (size_t)n + 4 + 0x40000 : 0;
#else
	return 0;
#endif
}

bool retro_serialize(void *data, size_t size)
{
#ifdef USE_STATE
	if(!emu) return false;
	long n = state_to_file();
	if(n <= 0 || (size_t)n + 4 > size) return false;
	char p[_MAX_PATH];
	state_path(p, sizeof(p));
	FILE *f = fopen(p, "rb");
	if(!f) return false;
	uint8_t *d = (uint8_t*)data;
	d[0] = n & 0xff; d[1] = (n >> 8) & 0xff; d[2] = (n >> 16) & 0xff; d[3] = (n >> 24) & 0xff;
	bool ok = fread(d + 4, 1, n, f) == (size_t)n;
	fclose(f);
	remove(p);
	return ok;
#else
	return false;
#endif
}

bool retro_unserialize(const void *data, size_t size)
{
#ifdef USE_STATE
	if(!emu || size < 4) return false;
	const uint8_t *d = (const uint8_t*)data;
	size_t n = d[0] | (d[1] << 8) | (d[2] << 16) | ((size_t)d[3] << 24);
	if(n == 0 || n + 4 > size) return false;
	char p[_MAX_PATH];
	state_path(p, sizeof(p));
	FILE *f = fopen(p, "wb");
	if(!f) return false;
	bool ok = fwrite(d + 4, 1, n, f) == n;
	fclose(f);
	if(ok) emu->load_state(p);
	remove(p);
	return ok;
#else
	return false;
#endif
}
void   retro_cheat_reset(void)                          { }
void   retro_cheat_set(unsigned i, bool e, const char *c) { }
bool   retro_load_game_special(unsigned t, const struct retro_game_info *g, size_t n) { return false; }
unsigned retro_get_region(void)                         { return RETRO_REGION_NTSC; }
void  *retro_get_memory_data(unsigned id)               { return NULL; }
size_t retro_get_memory_size(unsigned id)               { return 0; }
