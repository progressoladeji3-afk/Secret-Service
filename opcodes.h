#pragma once

#include <stdint.h>
#include "cleo.h"
#include "Mod.h"
#include "Utils/Log.h"
#include "Utils/Input.h"

#define __decl_op(__name, __int)  const char* NAME_##__name = #__name; const uint16_t OP_##__name = __int;

#define __handler_params          void *handle, uint32_t *ip, uint16_t opcode, const char *name

#define __reg_opcode              cleo->RegisterOpcode
#define __reg_func                cleo->RegisterOpcodeFunction

#define __reg_op_func(x, h)       __reg_opcode(OP_##x, h); __reg_func(NAME_##x, h);

#define __readParam(handle)       reinterpret_cast<cleo_ifs_t::data_t*>(cleo->ReadParam(handle))

extern cleo_ifs_t* cleo;

// Custom opcodes for SECRET SERVICE
// Range chosen to avoid conflict with ModPolicia (0x0F20+)
__decl_op(PROCESS_SECRETSERVICE, 0x0F30); // 0F30=1,process_secretservice deltaMs %1d%
__decl_op(SS_SEND_TOUCH,         0x0F31); // 0F31=2,ss_send_touch id %1d% state %2d%

static void PROCESS_SECRETSERVICE(__handler_params)
{
    int dt = __readParam(handle)->i;
    if (dt < 0) dt = 0;
    if (dt > 100) dt = 100;

    Mod::Update(dt);
    Mod::Draw();
}

static void SS_SEND_TOUCH(__handler_params)
{
    int touchId = __readParam(handle)->i;
    int state   = __readParam(handle)->i;

    Input::SetTouchState(touchId, state == 1);
}
