/*
	Skelton for retropc emulator

	[ libretro dependent ]

	The OSD (operating system dependent) layer of the libretro core: the
	same interface as win32/osd.h, without a window. The frontend (libretro.cpp)
	runs the EMU a frame at a time, takes the frame from the VM's screen buffer
	and the samples from the VM's sound buffer, and fills the key, joystick
	and mouse buffers the VM reads.
*/

#ifndef _LIBRETRO_OSD_H_
#define _LIBRETRO_OSD_H_

#include <stdio.h>
#include <stdint.h>
#include "../vm/vm.h"
#include "../common.h"
#include "../config.h"

// a host bitmap (printer output and screen buffers): 32-bit pixels, top-down
typedef struct bitmap_s {
	inline bool initialized()
	{
		return (lpBmp != NULL);
	}
	inline scrntype_t* get_buffer(int y)
	{
		return lpBmp + width * y;
	}
	int width, height;
	scrntype_t* lpBmp;
} bitmap_t;

typedef struct font_s {
	inline bool initialized()
	{
		return init;
	}
	_TCHAR family[64];
	int width, height, rotate;
	bool bold, italic;
	bool init;
} font_t;

typedef struct pen_s {
	inline bool initialized()
	{
		return init;
	}
	int width;
	uint8_t r, g, b;
	bool init;
} pen_t;

class FIFO;
class FILEIO;

#define OSD_CONSOLE_BLUE	1
#define OSD_CONSOLE_GREEN	2
#define OSD_CONSOLE_RED		4
#define OSD_CONSOLE_INTENSITY	8

class OSD
{
private:
	int lock_count;

	// input
	uint8_t key_status[256];	// Windows virtual key codes, as the VMs read them
#ifdef USE_JOYSTICK
	uint32_t joy_status[4];
#endif
#ifdef USE_MOUSE
	int32_t mouse_status[3];	// x, y, button (b0 = left, b1 = right)
	bool mouse_enabled;
#endif
	bool lost_focus;

	// screen
	bitmap_t vm_screen_buffer;
	int vm_screen_width, vm_screen_height;
	int vm_window_width, vm_window_height;
	int vm_window_width_aspect, vm_window_height_aspect;
	int host_window_width, host_window_height;

	// sound
	int sound_rate, sound_samples;
	int16_t* sound_out;
	int sound_out_samples;

public:
	OSD();
	~OSD() {}
	VM_TEMPLATE* vm;

	void initialize(int rate, int samples);
	void release();
	void power_off() {}
	void suspend() {}
	void restore() {}
	void lock_vm()
	{
		lock_count++;
	}
	void unlock_vm()
	{
		if(--lock_count < 0) lock_count = 0;
	}
	bool is_vm_locked()
	{
		return (lock_count != 0);
	}
	void force_unlock_vm()
	{
		lock_count = 0;
	}
	void sleep(uint32_t ms) {}
#ifdef USE_DEBUGGER
	void start_waiting_in_debugger() {}
	void finish_waiting_in_debugger() {}
	void process_waiting_in_debugger() {}
#endif

	// console (debugger): none in the core
	void open_console(int width, int height, const _TCHAR* title) {}
	void close_console() {}
	unsigned int get_console_code_page()
	{
		return 0;
	}
	void set_console_code_page(unsigned int cp) {}
	void get_console_cursor_position(int *x, int *y)
	{
		*x = *y = 0;
	}
	void set_console_cursor_position(int x, int y) {}
	void set_console_text_attribute(unsigned short attr) {}
	void write_console(const _TCHAR* buffer, unsigned int length) {}
	void write_console_char(const char* buffer, unsigned int length) {}
	void write_console_wchar(const wchar_t* buffer, unsigned int length) {}
	int read_console_input(_TCHAR* buffer, unsigned int length)
	{
		return 0;
	}
	bool is_console_key_pressed(int vk)
	{
		return false;
	}
	bool is_console_closed()
	{
		return true;
	}
	void close_debugger_console() {}

	// input
	void update_input();
	void key_down(int code, bool extended, bool repeat);
	void key_up(int code, bool extended);
	void key_down_native(int code, bool repeat);
	void key_up_native(int code);
	void key_lost_focus()
	{
		lost_focus = true;
	}
#ifdef USE_MOUSE
	void enable_mouse()
	{
		mouse_enabled = true;
	}
	void disable_mouse()
	{
		mouse_enabled = false;
	}
	void toggle_mouse()
	{
		mouse_enabled = !mouse_enabled;
	}
	bool is_mouse_enabled()
	{
		return mouse_enabled;
	}
#endif
	uint8_t* get_key_buffer()
	{
		return key_status;
	}
#ifdef USE_JOYSTICK
	uint32_t* get_joy_buffer()
	{
		return joy_status;
	}
#endif
#ifdef USE_MOUSE
	int32_t* get_mouse_buffer()
	{
		return mouse_status;
	}
#endif
#ifdef USE_AUTO_KEY
	bool now_auto_key;
#endif

	// screen
	double get_window_mode_power(int mode)
	{
		return 1.0;
	}
	int get_window_mode_width(int mode)
	{
		return vm_window_width;
	}
	int get_window_mode_height(int mode)
	{
		return vm_window_height_aspect;
	}
	void set_host_window_size(int window_width, int window_height, bool window_mode);
	void set_vm_screen_size(int screen_width, int screen_height, int window_width, int window_height, int window_width_aspect, int window_height_aspect);
	void set_vm_screen_lines(int lines) {}
	int get_vm_window_width()
	{
		return vm_window_width;
	}
	int get_vm_window_height()
	{
		return vm_window_height;
	}
	int get_vm_window_width_aspect()
	{
		return vm_window_width_aspect;
	}
	int get_vm_window_height_aspect()
	{
		return vm_window_height_aspect;
	}
	scrntype_t* get_vm_screen_buffer(int y);
	int draw_screen();
#ifdef ONE_BOARD_MICRO_COMPUTER
	void reload_bitmap() {}
#endif
	void capture_screen() {}
	bool start_record_video(int fps)
	{
		return false;
	}
	void stop_record_video() {}
	void restart_record_video() {}
	void add_extra_frames(int extra_frames) {}
	bool now_record_video;
#ifdef USE_SCREEN_FILTER
	bool screen_skip_line;
#endif

	// sound
	void update_sound(int* extra_frames);
	void mute_sound() {}
	void stop_sound() {}
	void start_record_sound() {}
	void stop_record_sound() {}
	void restart_record_sound() {}
	bool now_record_sound;

#if defined(USE_MOVIE_PLAYER) || defined(USE_VIDEO_CAPTURE)
	void get_video_buffer() {}
	void mute_video_dev(bool l, bool r) {}
#endif
#ifdef USE_MOVIE_PLAYER
	bool open_movie_file(const _TCHAR* file_path)
	{
		return false;
	}
	void close_movie_file() {}
	void play_movie() {}
	void stop_movie() {}
	void pause_movie() {}
	double get_movie_frame_rate()
	{
		return 30.0;
	}
	int get_movie_sound_rate()
	{
		return 44100;
	}
	void set_cur_movie_frame(int frame, bool relative) {}
	uint32_t get_cur_movie_frame()
	{
		return 0;
	}
	bool now_movie_play, now_movie_pause;
#endif
#ifdef USE_VIDEO_CAPTURE
	int get_cur_capture_dev_index()
	{
		return -1;
	}
	int get_num_capture_devs()
	{
		return 0;
	}
	_TCHAR* get_capture_dev_name(int index)
	{
		return (_TCHAR*)_T("");
	}
	void open_capture_dev(int index, bool pin) {}
	void close_capture_dev() {}
	void show_capture_dev_filter() {}
	void show_capture_dev_pin() {}
	void show_capture_dev_source() {}
	void set_capture_dev_channel(int ch) {}
#endif
#ifdef USE_PRINTER
	void create_bitmap(bitmap_t *bitmap, int width, int height);
	void release_bitmap(bitmap_t *bitmap);
	void create_font(font_t *font, const _TCHAR *family, int width, int height, int rotate, bool bold, bool italic);
	void release_font(font_t *font);
	void create_pen(pen_t *pen, int width, uint8_t r, uint8_t g, uint8_t b);
	void release_pen(pen_t *pen);
	void clear_bitmap(bitmap_t *bitmap, uint8_t r, uint8_t g, uint8_t b);
	int get_text_width(bitmap_t *bitmap, font_t *font, const char *text)
	{
		return 0;
	}
	void draw_text_to_bitmap(bitmap_t *bitmap, font_t *font, int x, int y, const char *text, uint8_t r, uint8_t g, uint8_t b) {}
	void draw_line_to_bitmap(bitmap_t *bitmap, pen_t *pen, int sx, int sy, int ex, int ey) {}
	void draw_rectangle_to_bitmap(bitmap_t *bitmap, int x, int y, int width, int height, uint8_t r, uint8_t g, uint8_t b) {}
	void draw_point_to_bitmap(bitmap_t *bitmap, int x, int y, uint8_t r, uint8_t g, uint8_t b) {}
	void stretch_bitmap(bitmap_t *dest, int dest_x, int dest_y, int dest_width, int dest_height, bitmap_t *source, int source_x, int source_y, int source_width, int source_height) {}
#endif
	void write_bitmap_to_file(bitmap_t *bitmap, const _TCHAR *file_path) {}
#ifdef USE_SOCKET
	int get_socket(int ch)
	{
		return -1;
	}
	void notify_socket_connected(int ch) {}
	void notify_socket_disconnected(int ch) {}
	void update_socket() {}
	bool initialize_socket_tcp(int ch)
	{
		return false;
	}
	bool initialize_socket_udp(int ch)
	{
		return false;
	}
	bool connect_socket(int ch, uint32_t ipaddr, int port)
	{
		return false;
	}
	void disconnect_socket(int ch) {}
	bool listen_socket(int ch)
	{
		return false;
	}
	void send_socket_data_tcp(int ch) {}
	void send_socket_data_udp(int ch, uint32_t ipaddr, int port) {}
	void send_socket_data(int ch) {}
	void recv_socket_data(int ch) {}
#endif
#ifdef USE_MIDI
	void send_to_midi(uint8_t data) {}
	bool recv_from_midi(uint8_t *data)
	{
		return false;
	}
#endif
	void invalidate_screen() {}

	// for libretro.cpp
	int get_vm_screen_width()
	{
		return vm_screen_width;
	}
	int get_vm_screen_height()
	{
		return vm_screen_height;
	}
	scrntype_t* get_vm_screen_pixels()
	{
		return vm_screen_buffer.lpBmp;
	}
	const int16_t* get_sound_out(int *samples)
	{
		*samples = sound_out_samples;
		return sound_out;
	}
	void set_joy_status(int port, uint32_t status)
	{
#ifdef USE_JOYSTICK
		if(port >= 0 && port < 4) joy_status[port] = status;
#endif
	}
	void set_mouse_status(int dx, int dy, int buttons)
	{
#ifdef USE_MOUSE
		mouse_status[0] = dx;
		mouse_status[1] = dy;
		mouse_status[2] = buttons;
#endif
	}
};

#endif
