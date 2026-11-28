/*
	The EMU's debugger hooks for the libretro core: the machines are built
	with USE_DEBUGGER as in the project, but the core has no debugger console
	(src/debugger.cpp is a Windows console), so it is never opened.
*/

#include "../emu.h"

#ifdef USE_DEBUGGER
void EMU::initialize_debugger()
{
	now_debugging = false;
#ifdef USE_STATE
	debugger_cpu_index = debugger_target_id = -1;
	request_save_state = request_load_state = -1;
#endif
}

void EMU::release_debugger()
{
}

void EMU::open_debugger(int cpu_index)
{
}

void EMU::close_debugger()
{
	now_debugging = false;
}

bool EMU::is_debugger_enabled(int cpu_index)
{
	return false;
}

void EMU::start_waiting_in_debugger()
{
	now_waiting_in_debugger = true;
}

void EMU::finish_waiting_in_debugger()
{
	now_waiting_in_debugger = false;
}

void EMU::process_waiting_in_debugger()
{
}
#endif
