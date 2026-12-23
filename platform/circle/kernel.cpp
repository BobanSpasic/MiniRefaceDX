#include "kernel.h"

#include <cmath>
#include <cstdio>
#include <sys/stat.h>

CKernel::CKernel()
: CStdlibAppStdio("MiniRefaceDX-Pi4-Smoke"),
  m_SysExOutput(),
  m_Runtime(m_SysExOutput, "/reface/voice")
{
}

CStdlibApp::TShutdownMode CKernel::Run()
{
    mLogger.Write(GetKernelName(), LogNotice,
                  "MiniRefaceDX Circle/Pi4 smoke test starting");

    // The runtime stores individual voices and system data under this path.
    // FAT/newlib must be mounted by CStdlibAppStdio before Run().
    (void) mkdir("/reface", 0777);
    (void) mkdir("/reface/voice", 0777);

    if (!m_Runtime.initialize())
    {
        mLogger.Write(GetKernelName(), LogPanic,
                      "Reface DX runtime initialization failed");
        return ShutdownHalt;
    }

    m_Runtime.onMidiMessage(0x90, 60, 100);

    float audio[2 * 192] = {};
    const minirefacedx::rdx::EngineStatus status =
        m_Runtime.renderStereo(audio, 192);

    m_Runtime.onMidiMessage(0x80, 60, 0);

    if (status != minirefacedx::rdx::EngineStatus::Ok)
    {
        mLogger.Write(GetKernelName(), LogPanic,
                      "Reface DX engine render failed");
        return ShutdownHalt;
    }

    float peak = 0.0f;
    for (unsigned i = 0; i < 384; ++i)
    {
        if (!std::isfinite(audio[i]))
        {
            mLogger.Write(GetKernelName(), LogPanic,
                          "Non-finite audio sample from Reface DX engine");
            return ShutdownHalt;
        }
        const float magnitude = std::fabs(audio[i]);
        if (magnitude > peak) peak = magnitude;
    }

    mLogger.Write(GetKernelName(), LogNotice,
                  "Reface DX engine rendered 192 stereo frames; peak=%f", peak);
    if (peak <= 1.0e-7f)
    {
        mLogger.Write(GetKernelName(), LogPanic,
                      "Reface DX smoke voice produced silence");
        return ShutdownHalt;
    }

    mLogger.Write(GetKernelName(), LogNotice,
                  "Smoke test complete. Audio hardware and MIDI glue are not yet connected");

    return ShutdownHalt;
}
