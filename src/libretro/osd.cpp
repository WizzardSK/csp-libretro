/*
	Skelton for retropc emulator

	[ libretro dependent ]

	The OSD layer of the libretro core: screen, sound and input buffers the
	VM works with. Keys follow win32/osd_input.cpp (key_status[] holds Windows
	virtual key codes: 0x80 while held, a count of frames to keep it after).
*/

#include <stdlib.h>
#include <string.h>
#include "../emu.h"
#include "../fifo.h"
#include "../fileio.h"

#define VK_SHIFT	0x10
#define VK_CONTROL	0x11
#define VK_MENU		0x12
#define VK_CAPITAL	0x14
#define VK_KANA		0x15
#define VK_KANJI	0x19
#define VK_LSHIFT	0xa0
#define VK_RSHIFT	0xa1
#define VK_LCONTROL	0xa2
#define VK_RCONTROL	0xa3
#define VK_LMENU	0xa4
#define VK_RMENU	0xa5

OSD::OSD()
{
	lock_count = 0;
	vm = NULL;
	memset(key_status, 0, sizeof(key_status));
#ifdef USE_JOYSTICK
	memset(joy_status, 0, sizeof(joy_status));
#endif
#ifdef USE_MOUSE
	memset(mouse_status, 0, sizeof(mouse_status));
	mouse_enabled = true;
#endif
#ifdef USE_AUTO_KEY
	now_auto_key = false;
#endif
	lost_focus = false;
	memset(&vm_screen_buffer, 0, sizeof(vm_screen_buffer));
	vm_screen_width = SCREEN_WIDTH;
	vm_screen_height = SCREEN_HEIGHT;
	vm_window_width = vm_window_width_aspect = SCREEN_WIDTH;
	vm_window_height = vm_window_height_aspect = SCREEN_HEIGHT;
	host_window_width = SCREEN_WIDTH;
	host_window_height = SCREEN_HEIGHT;
	sound_rate = 44100;
	sound_samples = 735;
	sound_out = NULL;
	sound_out_samples = 0;
	now_record_video = now_record_sound = false;
#ifdef USE_SCREEN_FILTER
	screen_skip_line = false;
#endif
#ifdef USE_MOVIE_PLAYER
	now_movie_play = now_movie_pause = false;
#endif
}

void OSD::initialize(int rate, int samples)
{
	sound_rate = rate;
	sound_samples = samples;
	sound_out = (int16_t*)calloc(samples * 2, sizeof(int16_t));
	sound_out_samples = 0;

	vm_screen_buffer.width = SCREEN_WIDTH;
	vm_screen_buffer.height = SCREEN_HEIGHT;
	vm_screen_buffer.lpBmp = (scrntype_t*)calloc(SCREEN_WIDTH * SCREEN_HEIGHT, sizeof(scrntype_t));
}

void OSD::release()
{
	free(sound_out);
	sound_out = NULL;
	free(vm_screen_buffer.lpBmp);
	vm_screen_buffer.lpBmp = NULL;
}

// ----------------------------------------------------------------------------
// input
// ----------------------------------------------------------------------------

void OSD::update_input()
{
	// release keys held for a number of frames (caps lock, kana)
	if(lost_focus) {
		for(int i = 0; i < 256; i++) {
			if(key_status[i] & 0x80) {
				key_status[i] &= 0x7f;
				if(!key_status[i]) {
					vm->key_up(i);
				}
			}
		}
	} else {
		for(int i = 0; i < 256; i++) {
			if(key_status[i] & 0x7f) {
				key_status[i] = (key_status[i] & 0x80) | ((key_status[i] & 0x7f) - 1);
				if(!key_status[i]) {
					vm->key_up(i);
				}
			}
		}
	}
	lost_focus = false;
	key_status[0] = 0;
#ifdef USE_MOUSE
	if(!mouse_enabled) {
		mouse_status[0] = mouse_status[1] = mouse_status[2] = 0;
	}
#endif
}

void OSD::key_down(int code, bool extended, bool repeat)
{
	key_down_native(code, repeat);
}

void OSD::key_up(int code, bool extended)
{
	key_up_native(code);
}

void OSD::key_down_native(int code, bool repeat)
{
	bool keep_frames = false;
	if(code == 0xf0) {
		code = VK_CAPITAL;
		keep_frames = true;
	} else if(code == 0xf1 || code == 0xf2) {
		code = VK_KANA;
		keep_frames = true;
	} else if(code == 0xf3 || code == 0xf4) {
		code = VK_KANJI;
		keep_frames = true;
	}
	if(code < 0 || code > 255) {
		return;
	}
	if(key_status[code] == 0 || keep_frames) {
		repeat = false;
	}
	key_status[code] = keep_frames ? KEY_KEEP_FRAMES : 0x80;
	uint8_t prev_shift = key_status[VK_SHIFT];
	uint8_t prev_control = key_status[VK_CONTROL];
	uint8_t prev_menu = key_status[VK_MENU];
	key_status[VK_SHIFT] = key_status[VK_LSHIFT] | key_status[VK_RSHIFT];
	key_status[VK_CONTROL] = key_status[VK_LCONTROL] | key_status[VK_RCONTROL];
	key_status[VK_MENU] = key_status[VK_LMENU] | key_status[VK_RMENU];
	if(code == VK_LSHIFT || code == VK_RSHIFT) {
		if(prev_shift == 0 && key_status[VK_SHIFT] != 0) {
			vm->key_down(VK_SHIFT, repeat);
		}
	} else if(code == VK_LCONTROL || code == VK_RCONTROL) {
		if(prev_control == 0 && key_status[VK_CONTROL] != 0) {
			vm->key_down(VK_CONTROL, repeat);
		}
	} else if(code == VK_LMENU || code == VK_RMENU) {
		if(prev_menu == 0 && key_status[VK_MENU] != 0) {
			vm->key_down(VK_MENU, repeat);
		}
	}
	vm->key_down(code, repeat);
}

void OSD::key_up_native(int code)
{
	if(code < 0 || code > 255 || key_status[code] == 0) {
		return;
	}
	if((key_status[code] &= 0x7f) != 0) {
		return;
	}
	vm->key_up(code);
	uint8_t prev_shift = key_status[VK_SHIFT];
	uint8_t prev_control = key_status[VK_CONTROL];
	uint8_t prev_menu = key_status[VK_MENU];
	key_status[VK_SHIFT] = key_status[VK_LSHIFT] | key_status[VK_RSHIFT];
	key_status[VK_CONTROL] = key_status[VK_LCONTROL] | key_status[VK_RCONTROL];
	key_status[VK_MENU] = key_status[VK_LMENU] | key_status[VK_RMENU];
	if(code == VK_LSHIFT || code == VK_RSHIFT) {
		if(prev_shift != 0 && key_status[VK_SHIFT] == 0) {
			vm->key_up(VK_SHIFT);
		}
	} else if(code == VK_LCONTROL || code == VK_RCONTROL) {
		if(prev_control != 0 && key_status[VK_CONTROL] == 0) {
			vm->key_up(VK_CONTROL);
		}
	} else if(code == VK_LMENU || code == VK_RMENU) {
		if(prev_menu != 0 && key_status[VK_MENU] == 0) {
			vm->key_up(VK_MENU);
		}
	}
}

// ----------------------------------------------------------------------------
// screen
// ----------------------------------------------------------------------------

void OSD::set_host_window_size(int window_width, int window_height, bool window_mode)
{
	if(window_width != -1) host_window_width = window_width;
	if(window_height != -1) host_window_height = window_height;
}

void OSD::set_vm_screen_size(int screen_width, int screen_height, int window_width, int window_height, int window_width_aspect, int window_height_aspect)
{
	if(screen_width <= 0 || screen_height <= 0) {
		return;
	}
	if(screen_width != vm_screen_width || screen_height != vm_screen_height || !vm_screen_buffer.lpBmp) {
		free(vm_screen_buffer.lpBmp);
		vm_screen_buffer.width = screen_width;
		vm_screen_buffer.height = screen_height;
		vm_screen_buffer.lpBmp = (scrntype_t*)calloc(screen_width * screen_height, sizeof(scrntype_t));
	}
	vm_screen_width = screen_width;
	vm_screen_height = screen_height;
	vm_window_width = (window_width != -1) ? window_width : screen_width;
	vm_window_height = (window_height != -1) ? window_height : screen_height;
	vm_window_width_aspect = (window_width_aspect != -1) ? window_width_aspect : vm_window_width;
	vm_window_height_aspect = (window_height_aspect != -1) ? window_height_aspect : vm_window_height;
}

scrntype_t* OSD::get_vm_screen_buffer(int y)
{
	if(!vm_screen_buffer.lpBmp || y < 0 || y >= vm_screen_buffer.height) {
		static scrntype_t dummy[4096];
		return dummy;
	}
	return vm_screen_buffer.get_buffer(y);
}

int OSD::draw_screen()
{
	// the VM draws into vm_screen_buffer; libretro.cpp hands it to the frontend
	vm->draw_screen();
	return 1;
}

// ----------------------------------------------------------------------------
// sound
// ----------------------------------------------------------------------------

// The VM's buffer holds sound_samples stereo samples, one frame's worth
// (libretro.cpp sizes it so): take them every frame.
void OSD::update_sound(int* extra_frames)
{
	*extra_frames = 0;
	uint16_t* buffer = vm->create_sound(extra_frames);
	if(buffer && sound_out) {
		memcpy(sound_out, buffer, sound_samples * 2 * sizeof(int16_t));
		sound_out_samples = sound_samples;
	} else {
		sound_out_samples = 0;
	}
}

// ----------------------------------------------------------------------------
// printer bitmaps (kept in memory, never shown)
// ----------------------------------------------------------------------------

#ifdef USE_PRINTER
void OSD::create_bitmap(bitmap_t *bitmap, int width, int height)
{
	bitmap->width = width;
	bitmap->height = height;
	bitmap->lpBmp = (scrntype_t*)calloc(width * height, sizeof(scrntype_t));
}

void OSD::release_bitmap(bitmap_t *bitmap)
{
	free(bitmap->lpBmp);
	bitmap->lpBmp = NULL;
}

void OSD::create_font(font_t *font, const _TCHAR *family, int width, int height, int rotate, bool bold, bool italic)
{
	font->width = width;
	font->height = height;
	font->rotate = rotate;
	font->bold = bold;
	font->italic = italic;
	font->init = true;
}

void OSD::release_font(font_t *font)
{
	font->init = false;
}

void OSD::create_pen(pen_t *pen, int width, uint8_t r, uint8_t g, uint8_t b)
{
	pen->width = width;
	pen->r = r;
	pen->g = g;
	pen->b = b;
	pen->init = true;
}

void OSD::release_pen(pen_t *pen)
{
	pen->init = false;
}

void OSD::clear_bitmap(bitmap_t *bitmap, uint8_t r, uint8_t g, uint8_t b)
{
	if(!bitmap->lpBmp) return;
	scrntype_t c = RGB_COLOR(r, g, b);
	for(int i = 0; i < bitmap->width * bitmap->height; i++) {
		bitmap->lpBmp[i] = c;
	}
}
#endif
