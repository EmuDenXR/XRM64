"""Generate portable XRM64 launchers with process-local XR experiment switches."""

from pathlib import Path


def portable_launchers(base: str) -> dict[str, str]:
    start = base.index('rem User profiles,')
    stop = base.index('"%~dp0XRM64.exe" %*', start)
    common = (
        '@echo off\n'
        'setlocal EnableExtensions DisableDelayedExpansion\n'
        'set "ERRORLEVEL="\n'
        'set "QT_PLUGIN_PATH=%~dp0plugins"\n'
        'set "RMG_XR_SOURCE_FRAME_COMPLETE=1"\n'
        'set "RMG_XR_EXPERIMENTAL_SOURCE_EPOCH=1"\n'
        'pushd "%~dp0" 2>nul\n'
        'if errorlevel 1 exit /b 3\n'
        'if not exist "%~dp0XRM64.exe" (\n'
        '  echo XRM64.exe is missing. Restore the complete portable package.\n'
        '  popd\n'
        '  exit /b 2\n'
        ')\n'
        + base[start:stop]
        + '"%~dp0XRM64.exe" %*\n'
        'set "_XRM64_EXIT=%ERRORLEVEL%"\n'
        'popd\n'
        'exit /b %_XRM64_EXIT%\n'
    )
    modes = {
        'XRM64.cmd': (0, 0, 0),
        'XRM64-Queue-Control.cmd': (1, 0, 0),
        'XRM64-Queue-Early.cmd': (2, 0, 0),
        'XRM64-Eye-FBO.cmd': (1, 1, 0),
        'XRM64-Scratch-Control.cmd': (0, 0, 0),
        'XRM64-Scratch-Reuse.cmd': (0, 0, 1),
    }
    launchers = {'XRM64-Launch-Common.cmd': common}
    for name, (queue, cache, scratch) in modes.items():
        command = (
            '@echo off\n'
            'setlocal EnableExtensions DisableDelayedExpansion\n'
            'set "ERRORLEVEL="\n'
            f'set "RMG_XR_PIPELINED_WAIT={queue}"\n'
            f'set "RMG_XR_CACHE_EYE_FBOS={cache}"\n'
            f'set "RMG_XR_SW_SCRATCH_REUSE={scratch}"\n'
        )
        if name != 'XRM64.cmd':
            command += (
                'set "RMG_XR_ELEMENT_CAPTURE=0"\n'
                'set "RMG_XR_PERF_LOG="\n'
                'set "RMG_XR_CAPTURE_GEOMETRY_BURST="\n'
                'set "RMG_XR_CAPTURE_AUTO_READY="\n'
                'set "RMG_XR_CAPTURE_BURST="\n'
            )
        launchers[name] = command + 'call "%~dp0XRM64-Launch-Common.cmd" %*\nexit /b %ERRORLEVEL%\n'
    return launchers


def write_launchers(package: Path, base: str) -> None:
    for name, command in portable_launchers(base).items():
        (package / name).write_text(command, encoding='utf-8', newline='\r\n')
