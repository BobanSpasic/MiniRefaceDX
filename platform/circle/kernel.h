#ifndef MINIREFACEDX_CIRCLE_KERNEL_H
#define MINIREFACEDX_CIRCLE_KERNEL_H

#include <circle_stdlib_app.h>
#include "../../src/midi/reface_dx_sysex_handler.h"
#include "../../src/platform/minidexed/reface_dx_runtime.h"

class CKernel : public CStdlibAppStdio
{
public:
    CKernel();
    CStdlibApp::TShutdownMode Run();

private:
    class NullSysExOutput : public minirefacedx::reface_dx::SysExOutput
    {
    public:
        bool writeSysEx(const uint8_t*, size_t) override { return false; }
    };

    NullSysExOutput m_SysExOutput;
    minirefacedx::platform::minidexed::RefaceDxRuntime m_Runtime;
};

#endif
